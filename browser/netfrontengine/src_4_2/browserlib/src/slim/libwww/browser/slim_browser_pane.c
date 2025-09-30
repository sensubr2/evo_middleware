/*
	slim_browser_pane.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#include <slim/hbbtv/oipf_externalevents.h>
#include <libwww/dom/private/oipf_application_manager_private.h>
#endif /* SLIM_CONFIG_USE_HBBTV */

#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#include <slim/private/libplate.h>
#endif

#ifdef STB_PATCHES_141
#ifdef USE_TIMING
#include "timing.h"
#endif
#endif /*STB_PATCHES_141*/

/* PaneLocalParam */
slim_bool
TPaneLocalParam_Init(TPaneLocalParam *self, slim_int in_id, BRLocalParam_TidyProc in_tidy, slim_int in_objsize, PaneLocalParam_DuplicateProc in_dup_proc)
{
	if(in_objsize < sizeof(TPaneLocalParam))
		return slim_false;
	if(!TBRLocalParam_Init(&self->fBase, in_id, in_tidy))
		return slim_false;
	self->fFlag = 0;
	self->fObjectSize = (slim_short)in_objsize;
	self->fDuplicate = in_dup_proc;
	return slim_true;
}

static slim_pix
TBrowserPane_DuplicateLocalParams(TBrowserPane *self, slim_pix in_root_pix, slim_bool in_save)
{
	TDataArenaVisit visit;
	slim_pix new_root, pix;
	TBrowser *br;
	TPaneLocalParam *param, *new_param;
	slim_bool ok;

	br = TBrowserPane_Browser(self);

	new_root = TBrowser_NewLocalParamRoot(br);
	if(!new_root)
		return slim_pix_nil;

	TDataArena_BeginVisit(&br->fDataArena, in_root_pix, &visit);
	param = TDataArena_VisitFirstChild(&br->fDataArena, &visit);
	ok = slim_true;
	while(param){
		if(in_save && !TPaneLocalParam_DoesUseHistory(param)){
			param = TDataArena_VisitNext(&br->fDataArena, &visit);
			continue;
		}
			
		pix = TDataArena_NewItem(&br->fDataArena, param->fObjectSize);
		if(!pix){
			ok = slim_false;
			break;
		}
		new_param = TDataArena_LockItem(&br->fDataArena, pix);
		if(param->fDuplicate){
			ok = (*param->fDuplicate)(param, new_param);
		}else{
			slim_memcpy(new_param, param, param->fObjectSize);
			ok = slim_true;
		}
		TDataArena_UnlockItem(&br->fDataArena, pix);
		if(!ok){
			TDataArena_RemoveItem(&br->fDataArena, pix);
			break;
		}
		TDataArena_ChainChildLast(&br->fDataArena, new_root, pix);
		param = TDataArena_VisitNext(&br->fDataArena, &visit);
	}
	TDataArena_EndVisit(&br->fDataArena, &visit);

	if(!ok){
		TBrowser_ClearLocalParamsX(br, new_root);
		TBrowser_DeleteLocalParamRoot(br, new_root);
		return slim_pix_nil;
	}
	return new_root;
}

#define TBrowserPane_MoveCurLocalParamToNext(self) TBrowserPane_MoveLocalParam((self), (self)->fCurrentLocalParams, (self)->fNextLocalParams, slim_false)

static void
TBrowserPane_MoveLocalParam(TBrowserPane *self, slim_pix in_src_root, slim_pix in_dest_root, slim_bool in_over_write)
{
	slim_int id;
	slim_pix cur, next, found;
	TPaneLocalParam *param;
	TBrowser *br;

	br = TBrowserPane_Browser(self);
	cur = TDataArena_FirstChild(&br->fDataArena, in_src_root);
	while(cur){
		next = TDataArena_NextItem(&br->fDataArena, cur);

		param = TBrowser_LocateLocalParam(br, cur);
		id = TBRLocalParam_ID(&param->fBase);
		TBrowser_UnlocateLocalParam(br, cur);

		found = TBrowser_FindLocalParamX(br, id, in_dest_root);
		if(found && in_over_write){
			TBrowser_DeleteLocalParam(br, found);
			found = slim_pix_nil;
		}
		if(!found){
			TDataArena_ChainChildLast(&br->fDataArena, in_dest_root, cur);
		}
		cur = next;
	}
}

slim_pix
TBrowserPane_SaveLocalParams(TBrowserPane *self)
{
	return TBrowserPane_DuplicateLocalParams(self, self->fCurrentLocalParams, slim_true);
}

slim_bool
TBrowserPane_LoadLocalParams(TBrowserPane *self, slim_pix in_root_pix)
{
	slim_pix tmp_pix;

	tmp_pix = TBrowserPane_DuplicateLocalParams(self, in_root_pix, slim_false);
	if(!tmp_pix)
		return slim_false;

	TBrowserPane_MoveLocalParam(self, tmp_pix, self->fCurrentLocalParams, slim_true);

	TBrowser_ClearLocalParamsX(TBrowserPane_Browser(self), tmp_pix);
	TBrowser_DeleteLocalParamRoot(TBrowserPane_Browser(self), tmp_pix);
	return slim_true;
}

slim_pix
TBrowserPane_AppendLocalParamX(TBrowserPane *self, TPaneLocalParam *in_param, slim_bool in_next)
{
	if(in_next && !self->fNextContent)
		return slim_pix_nil;
	return TBrowser_AppendLocalParamX(TBrowserPane_Browser(self), &in_param->fBase, in_param->fObjectSize,
		in_next ? self->fNextLocalParams : self->fCurrentLocalParams);
}

/* function */

static TBrowserPane *
BrowserPane_Alloc(TBrowserPaneClass *in_class)
{
	slim_int i;
	TBrowserPane *obj;

	obj = slim_nil;
	for (i = 0; i < SLIM_CONFIG_BROWSER_MAX_STATIC_PANES; i++){
		if (in_class->fBrowserPaneStore[i].fPaneFlag & SLIM_PANE_FREE){
			obj = &in_class->fBrowserPaneStore[i];
			break;
		}
	}
	if(!obj){
		SLIM_FROM_PUSH(SLIM_BROWSER_FROM_BROWSER);
		if (in_class->fAltAllocProc)
			obj = (*in_class->fAltAllocProc)(sizeof(TBrowserPane));
		else
			obj = slim_memory_alloc(sizeof(TBrowserPane));
		SLIM_FROM_POP();
	}
	if (obj){
		slim_memset(obj, 0, sizeof(TBrowserPane));
		obj->fPaneFlag = SLIM_PANE_NETDOCCHAIN_DONE|SLIM_PANE_PAGEMAKER_DONE;
	}
	return obj;
}

static void
TBrowserPane_Free(TBrowserPane *self)
{
	slim_int i;
	SLIM_ASSERT(!(self->fPaneFlag & SLIM_PANE_FREE));

	for(i = 0; i  <SLIM_CONFIG_BROWSER_MAX_STATIC_PANES; i++){
		if(&self->fClass->fBrowserPaneStore[i] == self){
			self->fPaneFlag = SLIM_PANE_FREE;
			return;
		}
	}

	/* must be allocated pane */
	if (self->fClass->fAltFreeProc)
		(*self->fClass->fAltFreeProc)(self);
	else
		slim_memory_free(self);
}

static void
TBrowserPane_PageMakerDone(TBrowserPane *self)
{
	TURLString original_url, url;
	TPageOutline *outline;
	slim_int chset;
	slim_bool root;
	TBrowserWindow *window = self->fBrowserWindow;
	TPageDepot *depot = &self->fPageDepot;
	TBrowserVisitInfo visit_info;
	slim_bool add_visitedlist = slim_true;

#ifdef SLIM_CONFIG_USE_WIDGET
	if (TBrowserWindow_WindowType(window) == SLIM_BRWIN_TYPE_WIDGET) {
		add_visitedlist = slim_false;
	}
#endif /* SLIM_CONFIG_USE_WIDGET */

	if (self->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE)
		return;

	depot->fFlag |= SLIM_DEPOT_CHECK_ONLOAD;
	TPageDepot_CheckDocumentOnload(depot);
	TPageDepot_AbandonInclusionList(depot);

	if (self->fPageLayout.fTrackingFocusOffset >= 0)
		self->fPageLayout.fTrackingFocusOffset = -1;

	if(!self->fTitle){
		TBrowserPane_ClearTitle(self);
	}

	/* add orignal url and current url to visited list */
	if (add_visitedlist && self->fContent &&
	    (!TBrowserWindow_IsViewerMode(window)
	     || TViewerWindow_IsVisitListEnabled((TViewerWindow *)window))
		) {
		original_url = TContent_OriginalURL(self->fContent);
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
		if (self->fSessionHistoryInfo && self->fSessionHistoryInfo->fPushURL) {
			url = self->fSessionHistoryInfo->fPushURL;
		} else {
			url = TContent_URL(self->fContent);
		}
#else
		url = TContent_URL(self->fContent);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
		root = (self == TBrowserWindow_RootPane(window)) ? slim_true : slim_false;

		outline = TBrowserPane_PageOutline(self);
		if (outline)
			chset = TPageOutline_ContentStringCharSet(outline);
		else
			chset = SLIM_CHARSET_UNKNOWN;

		TBrowserVisitInfo_Initialize(&visit_info);
		visit_info.fFlag = SLIM_BRVISIT_FLAG_BROWSER;
		if (root) {
			visit_info.fFlag |= SLIM_BRVISIT_FLAG_ROOT_DOC;
		}
		visit_info.fRequestFlag = TContent_RequestFlag(self->fContent);
		visit_info.fReferer = TContent_RefererX(self->fContent);
		slim_time_currenttime(&visit_info.fVisitTime);
		visit_info.fContentSpec = TContent_ContentSpec(self->fContent);

		/* Ugh!: cannot treat multiple redirection */
		if (url && original_url && TURLString_EqualUS(url, original_url))
			original_url = slim_nil;
		if (original_url != slim_nil) {
			visit_info.fFlag |= SLIM_BRVISIT_FLAG_REDIRECT;
			visit_info.fURL = original_url;
			visit_info.fTitle = slim_nil;
			visit_info.fTitleCharSet = SLIM_CHARSET_UNKNOWN;
			TBrowserVisit_Add(&window->fClass->fBrowserVisit, &visit_info);
		}
		if (url != slim_nil) {
			visit_info.fFlag &= ~SLIM_BRVISIT_FLAG_REDIRECT;
			visit_info.fURL = url;
			visit_info.fTitle = self->fTitle;
			visit_info.fTitleCharSet = chset;
			TBrowserVisit_Add(&window->fClass->fBrowserVisit, &visit_info);
		}
		TBrowserVisitInfo_Finalize(&visit_info);
	}

	self->fPaneFlag |= SLIM_PANE_PAGEMAKER_DONE;
	if (!self->fContent || !(TContent_By(self->fContent) & SLIM_CONTENT_BY_DOCWRITE))
		TBrowserWindow_DecrRootDocProgressCount(window, self, slim_nil);

	if(!(TBrowserPane_PageEditor(self)->fEditorFlag & SLIM_EDITOR_APPENDFINISHED)){
		/* for safety */
		TPageEditor_NotifyAppendFinished(TBrowserPane_PageEditor(self));
	}
	SLIM_PANE_SET_STATE(self, SLIM_PANE_STATE_DORMANT);

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	if (TBrowserPane_BrowsingMode(self) == SLIM_BROWSER_RAPID_BROWSING_MODE)
		return;
#endif
	if (self->fAutoReloadTime >= 0) {
		self->fAutoReloadFlag |= SLIM_PANE_AUTORELOAD_START;
		self->fAutoReloadStart = slimGetTickCount();
	}
	self->fAutoReloadFlag |= SLIM_PANE_AUTORELOAD_RELOADABLE;
}

/* API */

void
BrowserPane_Initialize(TBrowserPaneClass *in_class, TBrowser *in_browser, TBrowserPane *in_pane_storage,
					   TContentClass *in_content_class, TNetDocChainClass *in_docchain_class,
					   TPageLayoutClass *in_layout_class, TPageEditorClass *in_editor_class)
{
	slim_int i;
	
	slim_memset(in_class, 0, sizeof(TBrowserPaneClass));
	in_class->fBrowser = in_browser;
	in_class->fMaxPanes = ASE_SLIM_CONFIG_BROWSER_MAX_PANES;
	in_class->fBrowserPaneStore = in_pane_storage;
	in_class->fContentClass = in_content_class;
	in_class->fNetDocChainClass = in_docchain_class;
	in_class->fPageLayoutClass = in_layout_class;
	in_class->fPageEditorClass = in_editor_class;
	for (i = 0; i < SLIM_CONFIG_BROWSER_MAX_STATIC_PANES; i++)
		in_class->fBrowserPaneStore[i].fPaneFlag = SLIM_PANE_FREE;
	in_class->fSetPreferredMediaTypePagePrefProc = TBrowserPane_SetPreferredMediaTypePagePref;
	in_class->fRequestFrameProc = TBrowserPane_RequestFrame;

	in_class->fInitialStyleGroupFlag = SLIM_STYLEGROUP_MODE_PREFERRED;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	in_class->fCanOmitVirusCheck = slim_nil;
#endif
}

void
BrowserPane_Finalize(TBrowserPaneClass *in_class)
{
	/* do nothing */
}

TBrowserPane *
BrowserPane_New(TBrowserPaneClass *in_class, TBrowserWindow *in_window, TBrowserPane *in_parent, TAWSPane in_aws_pane)
{
	TBrowserPane *obj;
	TBrowser *br;

	if (!in_window)
		return slim_nil;
	br = in_window->fApp;
	if (in_window->fPanes >= in_window->fMaxPanesPerWindow)
		return slim_nil;
	obj = BrowserPane_Alloc(in_class);
	if (obj == slim_nil)
		return slim_nil;

	obj->fClass = in_class;
	obj->fCurrentLocalParams = TBrowser_NewLocalParamRoot(br);
	obj->fNextLocalParams = TBrowser_NewLocalParamRoot(br);
	if(!obj->fCurrentLocalParams || !obj->fNextLocalParams){
		if(obj->fCurrentLocalParams)
			TBrowser_DeleteLocalParamRoot(br, obj->fCurrentLocalParams);
		if(obj->fNextLocalParams)
			TBrowser_DeleteLocalParamRoot(br, obj->fNextLocalParams);
		TBrowserPane_Free(obj);
		return slim_nil;
	}

	(in_window->fApp->fPanes)++;
	(in_window->fPanes)++;
	obj->fNextFlag = SLIM_FLAG_NONE;
	obj->fParent = in_parent;
	obj->fAWSPane = in_aws_pane;
	if (in_parent) {
		obj->fAWSSplitter = in_parent->fAWSSplitter;
		if (in_parent->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED)
			obj->fPaneFlag |= SLIM_PANE_SCRIPT_STOPPED;
	}
	obj->fBrowserWindow = in_window;
	obj->fPaneDepth = in_parent ? in_parent->fPaneDepth + 1 : 1;
	TPagePref_Duplicate(&in_window->fWindowPref, &obj->fPanePref);
	TNetDocChain_Initialize(&obj->fNetDocChain, in_class->fNetDocChainClass);
	TNetDocChain_SetBrowserPane(&obj->fNetDocChain, obj);
	TPageDepot_Initialize(&obj->fPageDepot, in_class->fPageDepotClass, obj);
	TPageLayout_Initialize(&obj->fPageLayout, in_class->fPageLayoutClass, obj);
	TPageMaker_Initialize((TPageMaker *)&obj->fPageMakerStore);
	TBrowserWindow_AWSSetBrowserPane(in_window, in_aws_pane, obj);
	obj->fFocusedEventTarget = slim_pix_nil;
	obj->fLastFocusedEventTarget = slim_pix_nil;
	obj->fBackupFocusedTarget = slim_pix_nil;
	obj->fAutofocusTarget = slim_pix_nil;
	obj->fLastMouseDownX = obj->fLastMouseDownY = 0;
	obj->fUpdateLockCount = 0;
	obj->fTitle = slim_nil;
	obj->fNameStr = slim_nil;
#ifdef SLIM_CONFIG_LOOM
	obj->fNameStrUTF16 = slim_nil;
#endif
	obj->fSourceURL = slim_nil;
	obj->fFrameSetFocusedPane = 0;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
	obj->fRewindFlag = SLIM_FLAG_NONE;
#endif
	obj->fDefaultStyleGroup = slim_nil;
	obj->fSelectedStyleGroup = slim_nil;
	obj->fStyleGroupFlag = in_class->fInitialStyleGroupFlag;
	obj->fAutoReloadFlag = SLIM_FLAG_NONE;
	obj->fAutoReloadMode = SLIM_RELOAD_MODE_NORMAL_ALL;
	obj->fAutoReloadStart = obj->fAutoReloadTime = -1;

#ifdef SLIM_CONFIG_USE_TINYHTML
	obj->fBrowsingMode = in_window->fBrowsingMode;
#endif
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	obj->fRapidRenderingState = SLIM_PANE_RRSTATE_DORMANT;
	obj->fNextBrowsingMode = in_window->fBrowsingMode;
#endif
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	obj->fIsSessionHistory = slim_false;
	obj->fSessionHistoryInfo = slim_nil;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#ifdef SLIM_CONFIG_USE_HBBTV
	TSpecList_Initialize(&obj->fMappedApps,sizeof(TMappedApp));
#endif
	return obj;
}

void
TBrowserPane_NotifyContentState(TBrowserPane *self, slim_bool in_next, slim_bool in_final)
{
#ifndef STB_PATCHES_131
	slim_bool ok;
#endif

	slim_int *state_cur, state_channel;
	TURLString url;

	if(in_next){
		if(!self->fNextContent)
			return;
		state_cur = &self->fNextContentState;
		state_channel = TContent_ChannelState(self->fNextContent);
		url = TContent_URL(self->fNextContent);
	}else{
		if(!self->fContent)
			return;
		state_cur = &self->fCurrentContentState;
		state_channel = TContent_ChannelState(self->fContent);
		url = TContent_URL(self->fContent);
	}
	if(!url)
		return;

	if(in_final && *state_cur != -1)
		state_channel = SLIM_BROWSER_CONTENTSTATE_TRANSFERRED;
	if(state_channel == -1)
		return;

	if(*state_cur == state_channel || 
	   *state_cur == SLIM_BROWSER_CONTENTSTATE_TRANSFERRED ||
	   *state_cur == SLIM_BROWSER_CONTENTSTATE_READINGCACHE ||
	   *state_cur == SLIM_BROWSER_CONTENTSTATE_READINGFILE){
		return;
	}
	
	TBrowser_PostContentState(self->fBrowserWindow->fApp, self, state_channel, url);
	*state_cur = state_channel;
	return;
}

static void
TBrowserPane_AbortCurrentContent(TBrowserPane *self)
{
	if(!self->fContent)
		return;
	TBrowserPane_NotifyCurrentContentState_Final(self);
	if (!(self->fPaneFlag & SLIM_PANE_CONTENT_DONE)){
		self->fPaneFlag |= SLIM_PANE_CONTENT_DONE;
		if (!(TContent_By(self->fContent) & SLIM_CONTENT_BY_DOCWRITE))
			TBrowserWindow_DecrRootDocProgressCount(self->fBrowserWindow, self, self->fContent);
	}
	TContent_Abort(self->fContent);
}

static void
TBrowserPane_DeselectByTidying(TBrowserPane *self, slim_bool in_delete)
{
	TBrowserWindow *window = TBrowserPane_BrowserWindow(self);

	if (window->fSelectedPane == self) {
		if (!in_delete)
			window->fPendingSelectedPane = window->fSelectedPane;
		TBrowserWindow_SelectPane(window, slim_nil);	/* deselect automatically */
	}

	if (in_delete && window->fPendingSelectedPane == self)
		window->fPendingSelectedPane = slim_nil;
}

static void
TBrowserPane_ClearSelfPaneOfWindow(TBrowserPane *self)
{
	TBrowserWindow *window = TBrowserPane_BrowserWindow(self);

	if (window->fMouseDownPane == self) {
		window->fMouseDownPane = slim_nil;
	}
	if (window->fMouseMovePane == self) {
		window->fMouseMovePane = slim_nil;
	}
	if (window->fCursorPane == self) {
		window->fCursorPane = slim_nil;
	}
	if (window->fFocusedPane == self) {
		TBrowserPane_AWSNotifyFocus(window->fRootPane,
									window->fAWSWindow, window->fRootPane->fAWSPane, slim_nil,
									window->fAWSWindow, self->fAWSPane, slim_nil);
		window->fFocusedPane = slim_nil;
	}
	if (window->fTextSelectionPane == self) {
		window->fTextSelectionPane = slim_nil;
	}
}

static TBrowserPane*
TBrowserPane_GetParentIgnoreFrameSet(TBrowserPane *self)
{
	TBrowserPane *pane;

	pane = self->fParent;
	while (pane != slim_nil) {
		if (!(pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST)) {
			break;
		}
		pane = pane->fParent;
	}
	return pane;
}

static void
TBrowserPane_Delete(TBrowserPane *self)
{
	TBrowserWindow *window = self->fBrowserWindow;
	TPageFrameBase *frame;
	TBrowserPane *parent;

#ifdef SLIM_CONFIG_USE_HBBTV
	TSpecList_MakeEmpty(&self->fMappedApps);
	TSpecList_Finalize(&self->fMappedApps);
#endif

	parent = TBrowserPane_GetParentIgnoreFrameSet(self);
	if (self->fPageFramePix != slim_pix_nil && parent != slim_nil) {
		frame = TPageDepot_LocateItem(&(parent->fPageDepot), self->fPageFramePix);
		frame->fBrowserPane = slim_nil;
		TPageDepot_UnlocateItem(&(parent->fPageDepot), self->fPageFramePix);
	}

	SLIM_ASSERT(!TBrowserPane_IsStarted(self));
	SLIM_ASSERT((self->fPaneFlag & (SLIM_PANE_NETDOCCHAIN_DONE)) != SLIM_FLAG_NONE);
	SLIM_ASSERT((self->fPaneFlag & (SLIM_PANE_PAGEMAKER_DONE)) != SLIM_FLAG_NONE);

	SLIM_ASSERT(!self->fTitle);
	SLIM_ASSERT(!self->fNameStr);
	SLIM_ASSERT(!self->fSourceURL);
	SLIM_ASSERT(!self->fContent);
	SLIM_ASSERT(!self->fNextContent);

	TPageMaker_Finalize((TPageMaker *)&self->fPageMakerStore);
	TPageLayout_Finalize(&self->fPageLayout);
	TPageDepot_Finalize(&self->fPageDepot);
	TNetDocChain_Finalize(&self->fNetDocChain);

	TBrowserPane_ClearSelfPaneOfWindow(self);
	TBrowserPane_DeselectByTidying(self, slim_true /* delete */);

	if(window->fRootPane != self){
		/* AWSPane of RootPane must be deleted by AWSWindow */
		if (self->fPaneFlag & SLIM_PANE_IFRAMEROOT){
			TBrowserPane_AWSDeleteInsidePane(self);
		}else{
			TBrowserPane_AWSDeleteSplitPane(self);
		}
	}
	self->fFrameSetFocusedPane = 0;

	TBrowserPane_ClearLocalParams(self);
	TBrowser_DeleteLocalParamRoot(TBrowserPane_Browser(self), self->fCurrentLocalParams);
	TBrowserPane_ClearNextLocalParams(self);
	TBrowser_DeleteLocalParamRoot(TBrowserPane_Browser(self), self->fNextLocalParams);

	(window->fApp->fPanes)--;
	(window->fPanes)--;
	TBrowserPane_Free(self);
}

slim_bool
TBrowserPane_CanAllocNewPane(TBrowserPane *self, slim_int in_num)
{
	slim_int i;
	TBrowserPane *obj;

	if (self->fClass->fBrowser->fPanes + in_num > self->fClass->fMaxPanes ||
		self->fBrowserWindow->fPanes + in_num > self->fBrowserWindow->fMaxPanesPerWindow ||
		self->fPaneDepth + 1 > self->fBrowserWindow->fMaxPaneDepth) {
		return slim_false;
	}
	obj = &self->fClass->fBrowserPaneStore[0];
	for (i = 0; i < SLIM_CONFIG_BROWSER_MAX_STATIC_PANES; i++) {
		if (obj->fPaneFlag & SLIM_PANE_FREE)
			return slim_true;
		obj++;
	}

	/* Ugh!: fAltAllocProc may fail */
	return slim_true;
}

void
TBrowserPane_SetMarginAndScrolling(TBrowserPane *self, slim_int in_margin_width, slim_int in_margin_height,
	slim_int in_scrolling)
{
	TPageLayout_SetMarginAndScrolling(&self->fPageLayout, in_margin_width, in_margin_height, in_scrolling);
}

void
TBrowserPane_GetMarginAndScrolling(TBrowserPane *self, slim_int* out_margin_width, slim_int *out_margin_height,
	slim_int *out_scrolling)
{
	TPageLayout_GetMarginAndScrolling(&self->fPageLayout, out_margin_width, out_margin_height, out_scrolling);
}

slim_bool
TBrowserPane_Start(TBrowserPane *self, TNetDocEvaluator *in_evaluator)
{
	SLIM_ASSERT(!TBrowserPane_IsStarted(self));
	if(TBrowserPane_IsStarted(self)){
		return slim_false;
	}

	if (!TPageDepot_Start(&self->fPageDepot, SLIM_DEPOT_NORMAL)){
		return slim_false;
	}
	if (!TPageLayout_Start(&self->fPageLayout)) {
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_NORMAL);
		return slim_false;
	}
	if (!TNetDocChain_Start(&self->fNetDocChain, self->fContent, in_evaluator)) {
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_NORMAL);
		TPageLayout_Tidy(&self->fPageLayout);
		return slim_false;
	}
	self->fPaneFlag &= ~(SLIM_PANE_NETDOCCHAIN_DONE|SLIM_PANE_PAGEMAKER_DONE|SLIM_PANE_ABORT_ALL);
	if (!self->fContent || !(TContent_By(self->fContent) & SLIM_CONTENT_BY_DOCWRITE))
		TBrowserWindow_IncrRootDocProgressCount(self->fBrowserWindow, self, slim_nil);

	self->fPaneFlag |= SLIM_PANE_STARTED;
	TPageLayout_ResetDelayedScroll(&self->fPageLayout);
	TPageDepot_NotifyStartDocument(&self->fPageDepot);
	
#ifdef SLIM_CONFIG_USE_JAVASCRIPT_EXT
	if (self->fBrowserWindow->fApp->fStartJsExthandler)
		(*self->fBrowserWindow->fApp->fStartJsExthandler)(self);
#endif

	return slim_true;
}

static void
TBrowserPane_ClearAutoReload(TBrowserPane *self, slim_int in_method)
{
	self->fAutoReloadFlag = SLIM_FLAG_NONE;
	switch (in_method) {
	case SLIM_PANE_TIDY_RELOAD:
	case SLIM_PANE_TIDY_RENOVATE:
		break;
	default:
		self->fAutoReloadTime = -1;
		self->fAutoReloadMode = SLIM_RELOAD_MODE_NORMAL_ALL;
		break;
	}
}

#ifdef SLIM_CONFIG_USE_FEED
void
TBrowserPane_AdjustFeedPagePref(TBrowserPane *self)
{
	self->fPanePref.fFlag |= (SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET|SLIM_PAGEPREF_FLAG_DISABLE_META_HTTP_EQUIV|SLIM_PAGEPREF_FLAG_DISABLE_UNCERTAIN_INCLUSION);
	self->fPanePref.fFlag |= SLIM_PAGEPREF_FLAG_FORCE_XHTML_WITH_NS;
	self->fPanePref.fDepotFlag |= (SLIM_DEPOT_DISABLE_CSS_LINK|SLIM_DEPOT_DISABLE_CSS_IMPORT|SLIM_DEPOT_DISABLE_CSS_STYLETAG);
	self->fPanePref.fDepotFlag |= (SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE|SLIM_DEPOT_DISABLE_SCRIPT_SRC);
	self->fPanePref.fDepotFlag &= ~SLIM_DEPOT_IGNORE_NOSCRIPT;
}
#endif

slim_int
TBrowserPane_SetPagePref(TBrowserPane *self)
{
	slim_int type, abort_flag;
	slim_bool image, css, script, plugin;

	image = TBrowserPane_DisplayImage(self);
	css = ((TBrowserPane_CSSDisables(self) & (SLIM_DEPOT_DISABLE_CSS_LINK|SLIM_DEPOT_DISABLE_CSS_IMPORT))
		!= (SLIM_DEPOT_DISABLE_CSS_LINK|SLIM_DEPOT_DISABLE_CSS_IMPORT));
	script = !(TBrowserPane_ScriptDisables(self) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE);
	plugin = TBrowserPane_EnableEmbed(self);

	/* inherit window pref */
	TPagePref_Duplicate(&self->fBrowserWindow->fWindowPref, &self->fPanePref);

	if (self->fClass->fSetRequestPagePrefProc) {
		(*self->fClass->fSetRequestPagePrefProc)(self);
	}
	if (self->fCurrentPanePrefAdjuster && self->fCurrentPanePrefAdjuster->fAdjustRequestPagePrefProc) {
		(*self->fCurrentPanePrefAdjuster->fAdjustRequestPagePrefProc)(self);
	}

	type = SLIM_MIME_UNKNOWN;
	if (self->fContent != slim_nil) {
		type = TContent_ContentType(self->fContent);
	}

	if (self->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_DISABLE_FRAMESET_IN_IFRAME) {
		if ((self->fPaneFlag & (SLIM_PANE_IFRAMEROOT|SLIM_PANE_PSEUDO_FRAME)) == SLIM_PANE_IFRAMEROOT) {
			self->fPanePref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET;
		}
	}
#ifdef SLIM_CONFIG_USE_FEED
	if (self->fPaneFlag & SLIM_PANE_PSEUDO_PLACEHOLDER) {
		TBrowserPane_AdjustFeedPagePref(self);
	}
#endif
#ifdef SLIM_CONFIG_USE_TINYHTML
	/* modify pane depot flag for TinyHTML */
	switch (self->fBrowsingMode) {
	case SLIM_BROWSER_FULL_BROWSING_MODE:
		break;
	case SLIM_BROWSER_TEXT_BROWSING_MODE:
		self->fPanePref.fDepotFlag |= SLIM_DEPOT_TEXT_BROWSING_DISABLES;
		break;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	case SLIM_BROWSER_RAPID_BROWSING_MODE:
		if (MIMEInfo_IDIsHTML(TBrowser_MIMEInfoClass(TBrowserPane_Browser(self)), type)) {
			self->fPanePref.fDepotFlag |= SLIM_DEPOT_TEXT_BROWSING_DISABLES;
			self->fPanePref.fDepotFlag &= ~SLIM_DEPOT_AUTO_SET_FOCUS;
		}
		break;
#endif
	case SLIM_BROWSER_SIMPLE_BROWSING_MODE:
		self->fPanePref.fDepotFlag |= SLIM_DEPOT_SIMPLE_BROWSING_DISABLES;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
#endif

	if (!MIMEInfo_IDIsHTML(TBrowser_MIMEInfoClass(TBrowserPane_Browser(self)), type)
		&& type != SLIM_MIME_APPLICATION_X_VIEWER_ROOT) {
		self->fPanePref.fBlockHeightPolicy = SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL;
		self->fPanePref.fLineHeightPolicy = SLIM_PREF_LINEHEIGHTPOLICY_NORMAL;
		self->fPanePref.fExtFlag = SLIM_FLAG_NONE;
		self->fPanePref.fBlockWidthPolicy = SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL;
	}
#ifdef SLIM_CONFIG_USE_SMIL
	if (type == SLIM_MIME_TEXT_SMIL) {
		/* modify pane flag for SMIL */
		self->fPanePref.fFlag &= ~SLIM_PAGEPREF_FLAG_FITINTOPANE;
	}
#endif

	if (self->fClass->fSetPagePrefProc) {
		(*self->fClass->fSetPagePrefProc)(self);
	}
	if (self->fCurrentPanePrefAdjuster && self->fCurrentPanePrefAdjuster->fAdjustPagePrefProc) {
		(*self->fCurrentPanePrefAdjuster->fAdjustPagePrefProc)(self);
	}

	abort_flag = SLIM_FLAG_NONE;
	if (image && !TBrowserPane_DisplayImage(self))
		abort_flag |= SLIM_DEPOT_ABORTINCL_IMAGE;
	if (css && ((TBrowserPane_CSSDisables(self) & (SLIM_DEPOT_DISABLE_CSS_LINK|SLIM_DEPOT_DISABLE_CSS_IMPORT))
		 == (SLIM_DEPOT_DISABLE_CSS_LINK|SLIM_DEPOT_DISABLE_CSS_IMPORT)))
		abort_flag |= SLIM_DEPOT_ABORTINCL_STYLESHEET;
	if (script && (TBrowserPane_ScriptDisables(self) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE))
		abort_flag |= SLIM_DEPOT_ABORTINCL_SCRIPT;
	if (plugin && !TBrowserPane_EnableEmbed(self))
		abort_flag |= SLIM_DEPOT_ABORTINCL_NSP_STREAM;
	return abort_flag;
}

void
TBrowserPane_SetPreferredMediaTypePagePref(TBrowserPane *self)
{
	if (!TBrowserPane_RelyCSSPreferredMediaType(self))
		return;
	/* disable smartfit */
	self->fPanePref.fFlag &= ~SLIM_PAGEPREF_FLAG_FITINTOPANE;
	self->fPanePref.fTableLayout = SLIM_PREF_TABLELAYOUT_ORDINARY;
	self->fPanePref.fExtFlag &= ~(SLIM_PAGEPREF_EXFLG_SLASHINGFLOAT|SLIM_PAGEPREF_EXFLG_RESTRICT_HSPACE|SLIM_PAGEPREF_EXFLG_RESTRICT_VSPACE|
		SLIM_PAGEPREF_EXFLG_IGNORE_DISPLAY_NONE|SLIM_PAGEPREF_EXFLG_REVISE_POSITION|SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY|
		SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT|SLIM_PAGEPREF_EXFLG_CLIP_CANVAS_WIDTH);
	self->fPanePref.fMinFontSize = 0;
	self->fPanePref.fMaxFontSize = SLIM_INT_MAX;
	self->fPanePref.fBlockWidthPolicy = SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL;
	self->fPanePref.fBlockHeightPolicy = SLIM_PREF_BLOCKHEIGHTPOLICY_NORMAL;
	self->fPanePref.fLineHeightPolicy = SLIM_PREF_LINEHEIGHTPOLICY_NORMAL;
	self->fPanePref.fDepotFlag &= ~(SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND|SLIM_DEPOT_DISABLE_IMAGE_MARKER);
	self->fPanePref.fLuminanceThreshold = 0;
}

#define	SLIM_PANE_UNCHAIN_SELF		0x1
#define SLIM_PANE_RECHAIN_CHILDREN	0x2

#define SLIM_PANE_UNCHAIN_ONE		(SLIM_PANE_UNCHAIN_SELF|SLIM_PANE_RECHAIN_CHILDREN)

#define TBrowserPane_Unchain(self) (TBrowserPane_UnchainX((self),SLIM_PANE_UNCHAIN_SELF))
	/* unchain self and descendant panes from pane tree */

#define TBrowserPane_RechainChildren(self) (TBrowserPane_UnchainX((self),SLIM_PANE_RECHAIN_CHILDREN))
	/* rechain self's children as self's previous sibling */

#define TBrowserPane_UnchainOne(self) (TBrowserPane_UnchainX((self),SLIM_PANE_UNCHAIN_ONE))
	/* unchain self from pane tree, and rechain self's children as children of self's former parent */

static void
TBrowserPane_UpdatePaneDepth(TBrowserPane *self)
{
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	slim_int depth, dir;

	self->fPaneDepth = self->fParent ? self->fParent->fPaneDepth + 1 : 1;
	if (self->fFirstChild == slim_nil)
		return;

	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	pane = self;
	depth = self->fPaneDepth;
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		depth += TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		if (dir == SLIM_DOWN)
			pane->fPaneDepth = depth;
	}
}

static void
TBrowserPane_UnchainX(TBrowserPane *self, slim_int in_type)
{
	TBrowserPane *next, *parent, *prev, *child;

	parent = self->fParent;
	next = self->fNextSibling;
	child = self->fFirstChild;

	/* search previous sibling */
	if (parent && parent->fFirstChild != self) {
		prev = parent->fFirstChild;
		while (prev) {
			if (prev->fNextSibling == self)
				break;
			prev = prev->fNextSibling;
			SLIM_ASSERT(prev != slim_nil);
		}
	} else {
		prev = slim_nil;
	}

	/* unchain self */
	if (in_type & SLIM_PANE_UNCHAIN_SELF) {
		if (prev) {
			prev->fNextSibling = next;
		} else if (parent) {
			parent->fFirstChild = next;
		}
		self->fParent = self->fNextSibling = slim_nil;
		/* Ugh!: should update pane depth of self and descendants? */
	}

	/* rechain children */
	if (child == slim_nil)
		return;
	if (!(in_type & SLIM_PANE_RECHAIN_CHILDREN))
		return;

	if (prev) {
		prev->fNextSibling = child;
	} else if (parent) {
		parent->fFirstChild = child;
	}
	while (child) {
		child->fParent = parent;
		TBrowserPane_UpdatePaneDepth(child);
		if (child->fNextSibling == slim_nil) {
			if (in_type & SLIM_PANE_UNCHAIN_SELF)
				child->fNextSibling = next;
			else
				child->fNextSibling = self;
			break;
		}
		child = child->fNextSibling;
	}
	self->fFirstChild = slim_nil;
}

static void
TBrowserPane_ChainChildAfter(TBrowserPane *self, TBrowserPane *in_prev_pane, TBrowserPane *in_child_pane)
{
	SLIM_ASSERT(in_prev_pane == slim_nil || in_prev_pane->fParent == self);

	/* special case */
	if (in_prev_pane && in_prev_pane->fNextSibling == in_child_pane) {
		SLIM_ASSERT(in_child_pane->fParent == self);
		return;
	}
	if (in_prev_pane == slim_nil && self->fFirstChild == in_child_pane) {
		SLIM_ASSERT(in_child_pane->fParent == self);
		return;
	}

	TBrowserPane_Unchain(in_child_pane);

	if (in_prev_pane) {
		in_child_pane->fNextSibling = in_prev_pane->fNextSibling;
		in_prev_pane->fNextSibling = in_child_pane;
	} else {
		in_child_pane->fNextSibling = self->fFirstChild;
		self->fFirstChild = in_child_pane;
	}
	in_child_pane->fParent = self;
	TBrowserPane_UpdatePaneDepth(in_child_pane);
}

static void
TBrowserPane_TidyOne(TBrowserPane *self, slim_int in_method)
{
	TBrowserWindow *window;
	TPageFrameBase *frame;
	TBrowserPane *parent;
	window = self->fBrowserWindow;

	if (in_method == SLIM_PANE_TIDY_RENOVATE && (self->fPaneFlag & SLIM_PANE_WAITING_REUSE))
		return;

	/* process before tidying */
	TBrowserPane_PageMakerDone(self);
	if (self->fClass->fPaneTidyCallback)
		(*self->fClass->fPaneTidyCallback)(self, in_method);
	PageDepot_NotifyDeletePane(self->fPageDepot.fClass, self, (in_method == SLIM_PANE_TIDY_DELETE));
	TPageDepot_DeleteNPInstance(&self->fPageDepot);

	/* tidy components */
	TPageMaker_Tidy((TPageMaker *)&self->fPageMakerStore, in_method);
	self->fPaneFlag &= ~SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
	TPageLayout_Tidy(&self->fPageLayout);
	if (in_method == SLIM_PANE_TIDY_RENOVATE) {
		TNetDocChain_TidyForRestart(&self->fNetDocChain);
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_RENOVATE);
	} else {
		TNetDocChain_Tidy(&self->fNetDocChain);
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_NORMAL);

		self->fStyleGroupFlag = self->fClass->fInitialStyleGroupFlag;
		if (self->fSelectedStyleGroup) {
			TFixedString_Delete(self->fSelectedStyleGroup);
			self->fSelectedStyleGroup = slim_nil;
		}
	}
	if (self->fDefaultStyleGroup) {
		TFixedString_Delete(self->fDefaultStyleGroup);
		self->fDefaultStyleGroup = slim_nil;
	}

	/* tidy pane itself */
	self->fPaneFlag &= ~SLIM_PANE_STARTED;

	if (self->fContent && in_method != SLIM_PANE_TIDY_RENOVATE){
		TBrowserPane_AbortCurrentContent(self);
		TContent_Close(self->fContent);
		self->fContent = slim_nil;
		TInvokerInfo_Initialize(&self->fCurrentContentInvokerInfo);
	}

	if(in_method == SLIM_PANE_TIDY_CHANGECONTENT &&
		(TContent_By(self->fNextContent) & (SLIM_CONTENT_BY_RELOAD|SLIM_CONTENT_BY_REFRESH)))
		TBrowserPane_MoveCurLocalParamToNext(self);
	if(in_method != SLIM_PANE_TIDY_RENOVATE)
		TBrowserPane_ClearLocalParams(self);

	if(in_method == SLIM_PANE_TIDY_DELETE)
		TBrowserPane_CloseNextContent(self, SLIM_PANE_CLOSENEXT_DELETE);

	/* cancel frameset */
	if (self->fPaneFlag & SLIM_PANE_FRAMESETSCHEMA_APPLIED)
		TBrowserPane_CancelFrameSetSchema(self);

	/* invalidate renovating pane */
	if (in_method == SLIM_PANE_TIDY_RENOVATE) {
		self->fPaneFlag &= ~SLIM_PANE_FRAMESET_ROOT;
		self->fPaneFlag |= SLIM_PANE_WAITING_REUSE;
		parent = TBrowserPane_GetParentIgnoreFrameSet(self);
		if (self->fPageFramePix != slim_pix_nil && parent != slim_nil) {
			frame = TPageDepot_LocateItem(&(parent->fPageDepot), self->fPageFramePix);
			frame->fBrowserPane = slim_nil;
			TPageDepot_UnlocateItem(&(parent->fPageDepot), self->fPageFramePix);
		}
		self->fFramePix = self->fPageFramePix = slim_pix_nil;
	}

	/* zap pane related (pane and outline, editor, depot item related .... ) */
	TBrowser_ZapPaneRelatedCommands(window->fApp, self, in_method);
	/* !! CAUTION !!
	 * DO NOT add any codes that possibly post pane-related commands.
	 * they sould be added before ZapPaneRelatedCommands().
	 */

	self->fFocusedEventTarget = slim_pix_nil;
	self->fLastFocusedEventTarget = slim_pix_nil;
	self->fBackupFocusedTarget = slim_pix_nil;
	self->fAutofocusTarget = slim_pix_nil;

	if(in_method == SLIM_PANE_TIDY_RENOVATE){
		TBrowserPane_ClearTitle(self);
	}else if(self->fTitle){
		TString_Delete(self->fTitle);
		self->fTitle = slim_nil;
	}

	if (in_method == SLIM_PANE_TIDY_DELETE) {
		if (self->fNameStr) {
			TFixedString_Delete(self->fNameStr);
			self->fNameStr = slim_nil;
		}
#ifdef SLIM_CONFIG_LOOM
		if (self->fNameStrUTF16) {
			TSharedStringUTF16_Delete(self->fNameStrUTF16);
			self->fNameStrUTF16 = slim_nil;
		}
#endif
		if (self->fSourceURL) {
			TURLString_Delete(self->fSourceURL);
			self->fSourceURL = slim_nil;
		}
	} else {
		TPagePref_Duplicate(&self->fBrowserWindow->fWindowPref, &self->fPanePref);
	}

#ifdef SLIM_CONFIG_USE_TINYHTML
	switch (in_method) {
	case SLIM_PANE_TIDY_RENOVATE:
		/* keep rapid rendering state and browsing mode */
		break;
	default:
		self->fBrowsingMode = window->fBrowsingMode;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
		self->fRapidRenderingState = SLIM_PANE_RRSTATE_DORMANT;
		self->fNextBrowsingMode = window->fBrowsingMode;
#endif
		break;
	}
#endif
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	self->fSessionHistoryInfo = slim_nil;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#ifdef SLIM_CONFIG_DEBUG
/*	SLIM_DP(("MaxStayTime[ NetDoc=%d PageMaker=%d PageLayout=%d Depot=%d ]",
		self->fDebugNetDocChainMaxStayTime, self->fDebugPageMakerMaxStayTime,
		self->fDebugPageLayoutMaxStayTime, self->fDebugDepotMaxStayTime));	*/
	self->fDebugNetDocChainMaxStayTime = 0;
	self->fDebugPageMakerMaxStayTime = 0;
	self->fDebugPageLayoutMaxStayTime = 0;
	self->fDebugDepotMaxStayTime = 0;
#endif
}

void
TBrowserPane_Tidy(TBrowserPane *self, slim_int in_method)
{
	TBrowserPane *pane, *pane_next, *pane_parent;
	slim_int n;
	enum { eUP, eDOWN } up_down;
	TBrowserWindow *window = self->fBrowserWindow;

	up_down = eDOWN;
	pane = self;
	for (;;) {
		if (up_down == eDOWN) {
			if (in_method == SLIM_PANE_TIDY_RENOVATE || in_method == SLIM_PANE_TIDY_RELOAD) {
				if (pane != self)
					TBrowserPane_DeselectByTidying(pane, slim_false /* invalidate */);
				if (TBrowserPane_IsStarted(pane))
					TPageDepot_HideAllPageFrames(&pane->fPageDepot);
			}
			if (pane->fFirstChild)
				pane = pane->fFirstChild;
			else
				up_down = eUP;
		} else {
			TPageLayout *layout = &pane->fPageLayout;
			slim_int pend_left = -1, pend_top = -1, index = -1;
			slim_int track_left = -1, track_top = -1, offset = -1;
			slim_bool pending = slim_false, tracking = slim_false, wait_delayed_scroll = slim_false;

			if (TBrowserPane_IsStarted(pane)) {
				switch (in_method) {
				case SLIM_PANE_TIDY_CHANGECONTENT:
					pending = tracking = (pane == self);
					break;
				case SLIM_PANE_TIDY_RELOAD:
					TPageLayout_GetPendingParams(layout, &pend_left, &pend_top, &index);
					pending = tracking = slim_true;
					break;
				case SLIM_PANE_TIDY_RENOVATE:
					if (pane->fPaneFlag & SLIM_PANE_WAITING_CHANGE_I18NPARAM) {
						TPageLayout_GetPendingParams(layout, &pend_left, &pend_top, &index);
						pending = tracking = slim_true;
					} else {
						wait_delayed_scroll = TPageLayout_GetPendingParams(layout, &pend_left, &pend_top, &index);
						TPageLayout_GetTrackingParams(layout, &track_left, &track_top, &offset);
						if (offset >= 0) {
							pending = wait_delayed_scroll;
							tracking = slim_true;
						} else {
							pending = slim_true;
							tracking = slim_false;
							if (pend_top >= 0)
								wait_delayed_scroll = slim_true;
						}
					}
					break;
				default:
					break;
				}
			}
			TBrowserPane_ClearAutoReload(pane, in_method);
			if (pane == self) {
				if (in_method == SLIM_PANE_TIDY_RELOAD)
					TBrowserPane_TidyOne(pane, SLIM_PANE_TIDY_CHANGECONTENT);
				else
					TBrowserPane_TidyOne(pane, in_method);
				pane->fPaneFlag &= ~SLIM_PANE_WAITING_REUSE;
				if (pending)
					TBrowserPane_PendingScrollAndFocus(pane, pend_left, pend_top, index);
				if (tracking)
					TBrowserPane_TrackingTarget(pane, track_left, track_top, offset);
				if (wait_delayed_scroll)
					layout->fFlag |= SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
				else
					layout->fFlag &= ~SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
				break;
			}
			if ((in_method == SLIM_PANE_TIDY_RENOVATE || in_method == SLIM_PANE_TIDY_RELOAD)
				&& !(pane->fPaneFlag & (SLIM_PANE_FRAMESET_NEST|SLIM_PANE_DUMMYPANE))) {
				TBrowserPane_TidyOne(pane, SLIM_PANE_TIDY_RENOVATE);
				TBrowserPane_ClearSelfPaneOfWindow(pane);
				if (pending)
					TBrowserPane_PendingScrollAndFocus(pane, pend_left, pend_top, index);
				if (tracking)
					TBrowserPane_TrackingTarget(pane, track_left, track_top, offset);
				if (wait_delayed_scroll)
					layout->fFlag |= SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
				else
					layout->fFlag &= ~SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
#ifdef SLIM_CONFIG_USE_TINYHTML
				if (in_method == SLIM_PANE_TIDY_RELOAD) {
					pane->fBrowsingMode = window->fBrowsingMode;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
					pane->fRapidRenderingState = SLIM_PANE_RRSTATE_DORMANT;
					pane->fNextBrowsingMode = window->fBrowsingMode;
#endif
				}
#endif
			} else {
				TBrowserPane_TidyOne(pane, SLIM_PANE_TIDY_DELETE);
			}
			if (pane->fNextSibling) {
				pane = pane->fNextSibling;
				up_down = eDOWN;
			} else {
				pane = pane->fParent;
			}
		}
	}

	up_down = eDOWN;
	pane = self;
	for (;;) {
		if (up_down == eDOWN) {
			pane_next = pane->fFirstChild;
			if (pane_next == slim_nil) {
				pane_next = pane;
				up_down = eUP;
			}
		} else {
			pane_next = pane->fNextSibling;
			pane_parent = pane->fParent;
			if (pane == self) {
				switch (in_method) {
				case SLIM_PANE_TIDY_RENOVATE:
				case SLIM_PANE_TIDY_RELOAD:
					if (pane->fPaneFlag & (SLIM_PANE_DUMMYPANE|SLIM_PANE_FRAMESET_NEST))
						TBrowserPane_RechainChildren(pane);
					break;
				case SLIM_PANE_TIDY_DELETE:
					TBrowserPane_Delete(pane);
					break;
				default:
					pane->fFirstChild = slim_nil;
					break;
				}
				break;
			} else {
				if (in_method == SLIM_PANE_TIDY_RENOVATE || in_method == SLIM_PANE_TIDY_RELOAD) {
					if (pane->fPaneFlag & (SLIM_PANE_DUMMYPANE|SLIM_PANE_FRAMESET_NEST)) {
						TBrowserPane_UnchainOne(pane);
						/* Tidy child pane */
						TBrowserPane_TidyOne(pane, SLIM_PANE_TIDY_DELETE);
						/* Delete child pane */
						TBrowserPane_Delete(pane);
					}
				} else {
					if (pane_parent && pane_parent->fFirstChild == pane)
						pane_parent->fFirstChild = pane_next;
					/* Tidy child pane */
					TBrowserPane_TidyOne(pane, SLIM_PANE_TIDY_DELETE);
					/* Delete child pane */
					TBrowserPane_Delete(pane);
				}
			}
			if (pane_next)
				up_down = eDOWN;
			else
				pane_next = pane_parent;
		}
		pane = pane_next;
	}

	if (window->fFocusedPane == slim_nil && in_method != SLIM_PANE_TIDY_DELETE) {
		if (window->fSelectedPane == slim_nil || TBrowserPane_IsDescendantPane(self, window->fSelectedPane)) {
			window->fFocusedPane = self;
		}
		pane = self;
		while (pane != window->fRootPane) {
			if (!TBrowserPane_IsFrameSet(pane->fParent) || pane == pane->fParent || pane->fParent == slim_nil)
				break;
			n = 0;
			pane_next = pane->fParent->fFirstChild;
			for (;;) {
				if (pane_next == pane)
					break;
				pane_next = pane_next->fNextSibling;
				if (!pane_next) {
					n = 0;
					break;
				} else {
					n++;
				}
			}
			pane = pane->fParent;
			pane->fFrameSetFocusedPane = n;
		}
	}
	if (window->fTextSelectionPane == slim_nil && in_method != SLIM_PANE_TIDY_DELETE)
		window->fTextSelectionPane = self;
}

void
TBrowserPane_DeleteWithDescendants(TBrowserPane *self)
{
	TBrowserHistory_NotifyDeletePane(&self->fBrowserWindow->fHistory, self);
	self->fPageFramePix = self->fFramePix = slim_pix_nil;
	TBrowserPane_DeselectByTidying(self, slim_true);
	TBrowserPane_Unchain(self);
	TBrowserPane_Tidy(self, SLIM_PANE_TIDY_DELETE);
}

static slim_int
TBrowserPane_CheckContent(TBrowserPane *self, slim_int *out_sleep)
{
	if(self->fNextContent){
		if (TContent_CheckDone(self->fNextContent)
		    || (TContent_SpecFlag(self->fNextContent) & (SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL))
		    == (SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL)){
			/* see TBrowserPane_ChangeContent */
			switch (self->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) {
			case SLIM_PANE_UNLOAD_FIRED:
				return SLIM_POLL_CONTINUE;
			default:
				break;
			}
			/* handle next content */
			*out_sleep = 0;
			return SLIM_POLL_BREAK;
		}
		TBrowserPane_NotifyNextContentState(self);
	} else {
		TBrowserPane_NotifyCurrentContentState(self);
	}

	return SLIM_POLL_CONTINUE;
}

static void
TBrowserPane_InvalFocusTarget(TBrowserPane *self)
{
	TRect r;
	TPageDepot *depot;
	TPageLayout *layout;
	TPageEventTarget *target;
	slim_pix pix;
	slim_bool update;

	depot = TBrowserPane_PageDepot(self);
	pix = self->fFocusedEventTarget;
	SLIM_ASSERT(pix != slim_pix_nil);
	target = TPageDepot_LockItem(depot, pix);
	update = TPageDepot_FocusTargetInvalRect(depot, pix, (TPageFocusTarget *)target, &r);
	TPageDepot_UnlockItem(depot, pix);
	if (update) {
		layout = &self->fPageLayout;
		TRect_Offset(&r, -layout->fDisplayLeft, -layout->fDisplayTop);
		TBrowserPane_AWSInvalRect(self, &r);
		TBrowserPane_AWSUpdatePane(self);
	}
}

static void
TBrowserPane_UpdateFocusStyleForRePageMake(TBrowserPane *self)
{
	TRect r;
	TPageDepot *depot;
	TPageEventTarget *evt;
	TPageEventListener_ObserveState *listener;
	slim_pix pix, listener_pix;
	slim_int pseudo;
	slim_bool pre_invalidated, pre_focused, ans, update_now;

	if (!TBrowserPane_IsStarted(self))
		return;
	depot = TBrowserPane_PageDepot(self);
	pix = self->fFocusedEventTarget;
	if (pix == slim_pix_nil) {
		SLIM_DP(("Fail to UpdateFocus: lost EventTarget"));
		return;
	}
	if (pix != self->fBackupFocusedTarget) {
		SLIM_DP(("Omit UpdateFocus: Current focused target differs to the one right before RePageMake"));
		return;
	}
	evt = (TPageEventTarget *)TPageDepot_LocateItem(depot, pix);
	pre_invalidated = evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED;
	TPageDepot_UnlocateItem(depot, pix);
	if (pre_invalidated) {
		SLIM_DP(("Omit UpdateFocus: forcesed target is invalidated"));
		return;
	}

	listener_pix = TPageDepot_FindEventListenerByType(depot, pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE);
	if (listener_pix == slim_pix_nil) {
		SLIM_DP(("Fail to UpdateFocusStyle(no listener for the EventTarget) : invalidate the target area instead of update style"));
		TBrowserWindow_ScrollFrameIntoView(self->fBrowserWindow, TBrowserWindow_RootPane(self->fBrowserWindow), self, pix, slim_true);
		TBrowserPane_InvalFocusTarget(self);
		return;
	}
	evt = (TPageEventTarget *)TPageDepot_LockItem(depot, pix);
	listener = TPageDepot_LockItem(depot, listener_pix);
	pre_focused = evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS;
	evt->fEventTargetFlag &= ~SLIM_PAGEEVENT_TARGET_FOCUS;
	ans = TPageDepot_HandleObserveState_Prepare(depot, pix, evt, listener_pix, listener,
												&r, &pseudo, &update_now,
												SLIM_PAGEEVENT_TYPEID_FOCUS);
	if (ans) {
		SLIM_ASSERT(evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS);
		TPageDepot_HandleObserveState(depot, evt, listener, pseudo, SLIM_PAGEEVENT_TYPEID_NONE);
		TBrowserWindow_ScrollFrameIntoView(self->fBrowserWindow, TBrowserWindow_RootPane(self->fBrowserWindow), self, pix, slim_true);
	} else {
		SLIM_DP(("Fail to UpdateFocus: miss in preparing"));
		if (pre_focused) {
			evt->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_FOCUS;
		}
	}
	TPageDepot_UnlockItem(depot, listener_pix);
	TPageDepot_UnlockItem(depot, pix);
}

void
TBrowserPane_ReadyUpdateFocusStyleForRePageMake(TBrowserPane *self)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	slim_pix pix;

	if (self->fBackupFocusedTarget != slim_pix_nil)
		return;
	if (!TBrowserPane_IsStarted(self))
		return;
	if (!TBrowserPane_IsRePageMakeStarted(self))
		return;

	pix = self->fFocusedEventTarget;
	if (pix != slim_pix_nil) {
		depot = TBrowserPane_PageDepot(self);
		evt = TPageDepot_LocateItem(depot, pix);
		if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INVALIDATED)
			self->fBackupFocusedTarget = pix;
		TPageDepot_UnlocateItem(depot, pix);
	}
}

/*
 * in_finish_type: SLIM_PANE_REPAGEMAKE_NOTIFY_XXX
 */
static void
TBrowserPane_EndRePageMake(TBrowserPane *self, slim_int in_finish_type)
{
	BrowserPane_NotifyRePageMakeStateProc proc;
	slim_bool started;

	SLIM_ASSERT(in_finish_type == SLIM_PANE_REPAGEMAKE_STATE_DONE ||
				in_finish_type == SLIM_PANE_REPAGEMAKE_STATE_ABORTED);
	started = TBrowserPane_IsRePageMakeStarted(self);
	self->fPaneFlag &= ~SLIM_PANE_REPAGEMAKE_BYUSER;
	self->fBackupFocusedTarget = slim_pix_nil;
	if (started) {
		proc = self->fClass->fNotifyRePageMakeStateProc;
		if (proc != slim_nil) {
			(*proc)(self, in_finish_type);
		}
	}
}

#define TBrowserPane_EnterProgress(self) ((self)->fPaneFlag |= SLIM_PANE_IN_PROGRESS)
#define TBrowserPane_LeaveProgress(self) ((self)->fPaneFlag &= ~SLIM_PANE_IN_PROGRESS)

slim_int
TBrowserPane_ProgressOne(TBrowserPane *self, slim_int *out_sleep)
{
	slim_int poll, style_poll, pmaker_poll, layout_poll, min_sleep;
	slim_int t, ret;
	slim_bool need_auto_reload = slim_false;
	slim_bool layout_busy_pre, layout_busy_post;
#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount();
#endif

	if (self->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
		/* not enter progress */
		*out_sleep = SLIM_INT_MAX;
		return SLIM_POLL_DONE;
	}

	TBrowserPane_LockUpdate(self);
	TBrowserPane_EnterProgress(self);

	SLIM_PANE_START_COUNT(self, SLIM_PANE_MODULE_DEPOT);
	SLIM_LOG_FUNCENTER(TPageDepot, Progress, &self->fPageDepot, ("slim_false"));
	min_sleep = TPageDepot_Progress(&self->fPageDepot, slim_false /* include NOT safe */);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	SLIM_PANE_END_COUNT(self, SLIM_PANE_MODULE_DEPOT);
#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount() - t;
	if (self->fDebugDepotMaxStayTime < t)
		self->fDebugDepotMaxStayTime = t;
#endif

	poll = TBrowserPane_CheckContent(self, out_sleep);
	if(poll != SLIM_POLL_CONTINUE){
		ret = poll;
		goto finish;
	}
	
#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount();
#endif

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	SLIM_PANE_START_COUNT(self, SLIM_PANE_MODULE_NETDOC);
	SLIM_LOG_FUNCENTER(TNetDocChain, Progress, &self->fNetDocChain, (""));
	poll = TNetDocChain_Progress(&self->fNetDocChain, &min_sleep);
	SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), min_sleep));
	SLIM_PANE_END_COUNT(self, SLIM_PANE_MODULE_NETDOC);
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_NETDOC, poll);
#endif
	if (poll & SLIM_POLL_DONEBIT) {
		self->fPaneFlag |= SLIM_PANE_NETDOCCHAIN_DONE;
	} else {
		min_sleep = 0;
	}

#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount() - t;
	if (self->fDebugNetDocChainMaxStayTime < t)
		self->fDebugNetDocChainMaxStayTime = t;
#endif

	if ((self->fPageDepot.fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_DONOTPROGRESS)) == SLIM_DEPOT_STARTED) {
		/* apply stylesheets requested in TNetDocChain_Progress() */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
		Log_StartOne();
#endif
		SLIM_LOG_FUNCENTER(TPageDepot, StyleSheetsProgress, &self->fPageDepot, (""));
		style_poll = TPageDepot_StyleSheetsProgress(&self->fPageDepot);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(style_poll)));
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
		Log_EndOne(SLIM_LOGGING_STYLESHEET, style_poll);
#endif
		if (!(style_poll & SLIM_POLL_DONEBIT))
			min_sleep = 0;

		/* maintain image inclusion list to clean up pixmap of swapped out images */
		/*disabled as the swapped image in the MC are not deleted only last decoded image  */
		/*TPageDepot_MaintainImageInclusion(&self->fPageDepot);*/
		/* maintain stylesheet inclusion list to clean up swapped out stylesheets */
		TPageDepot_MaintainStyleSheetsInclusion(&self->fPageDepot);
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
		TPageDepot_RestartImageInclusion(&self->fPageDepot);
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
	}

#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount();
#endif

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	SLIM_PANE_START_COUNT(self, SLIM_PANE_MODULE_PAGEMAKE);
	SLIM_ASSERT(!(TBrowserPane_Browser(self)->fBrowserFlag & SLIM_BROWSER_IN_PMAKERPROGRESS));
	SLIM_LOG_FUNCENTER(TPageMaker, Progress, &self->fPageMakerStore, (""));
	pmaker_poll = TPageMaker_Progress((TPageMaker *)&self->fPageMakerStore);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(pmaker_poll)));
	TBrowserPane_Browser(self)->fBrowserFlag &= ~SLIM_BROWSER_IN_PMAKERPROGRESS; /* for safety */
	SLIM_PANE_END_COUNT(self, SLIM_PANE_MODULE_PAGEMAKE);
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_PAGEMAKER, pmaker_poll);
#endif
	if (!(pmaker_poll & SLIM_POLL_DONEBIT))
		min_sleep = 0;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	TPageDepot_CheckAndPostDetectVirus(&self->fPageDepot);
#endif

	if (!(self->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE) && (pmaker_poll & SLIM_POLL_DONE))
		TBrowserPane_PageMakerDone(self);

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	TPageDepot_PostVirusCheckLog(&self->fPageDepot);
#endif

#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount() - t;
	if (self->fDebugPageMakerMaxStayTime < t)
		self->fDebugPageMakerMaxStayTime = t;
	t = slimGetTickCount();
#endif

	layout_busy_pre = TPageLayout_IsEditorFormatBusy(&self->fPageLayout);
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	SLIM_PANE_START_COUNT(self, SLIM_PANE_MODULE_LAYOUT);
	SLIM_LOG_FUNCENTER(TPageLayout, Progress, &self->fPageLayout, (""));
	layout_poll = TPageLayout_Progress(&self->fPageLayout);
	SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(layout_poll)));
	SLIM_PANE_END_COUNT(self, SLIM_PANE_MODULE_LAYOUT);
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_LAYOUT, layout_poll);
#endif
	if (!(layout_poll & SLIM_POLL_DONEBIT))
		min_sleep = 0;
	layout_busy_post = TPageLayout_IsEditorFormatBusy(&self->fPageLayout);
	if (layout_busy_pre && !layout_busy_post & (layout_poll & SLIM_POLL_DONEBIT)) {
		if (SLIM_PREF_WAITDECODEIMAGE_DELAYED == TBrowserWindow_WaitDecodeImage(self->fBrowserWindow)) {
			if (0 < TPageDepot_StartAllImageDecode(&self->fPageDepot))
				min_sleep = 0;
		}

		if ((pmaker_poll & SLIM_POLL_DONE) && TBrowserPane_IsRePageMakeStarted(self)) {
			TBrowserPane_UpdateFocusStyleForRePageMake(self);
			TBrowserPane_EndRePageMake(self, SLIM_PANE_REPAGEMAKE_STATE_DONE);
		}
	}

#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount() - t;
	if (self->fDebugPageLayoutMaxStayTime < t)
		self->fDebugPageLayoutMaxStayTime = t;
#endif

	if (self->fContent && self->fAutoReloadTime >= 0
		&& (self->fAutoReloadFlag & SLIM_PANE_AUTORELOAD_RELOADABLE)
		&& (self->fAutoReloadFlag & SLIM_PANE_AUTORELOAD_START)) {
		t = slimGetTickCount();
		if (t - self->fAutoReloadStart > self->fAutoReloadTime) {
			need_auto_reload = slim_true;
		} else {
			min_sleep = SLIM_MIN(min_sleep, self->fAutoReloadStart + self->fAutoReloadTime - t);
		}
	}

	if (self->fContent && !(self->fPaneFlag & SLIM_PANE_CONTENT_DONE) && TContent_CheckDone(self->fContent)){
		self->fPaneFlag |= SLIM_PANE_CONTENT_DONE;
		if (!(TContent_By(self->fContent) & SLIM_CONTENT_BY_DOCWRITE))
			TBrowserWindow_DecrRootDocProgressCount(self->fBrowserWindow, self, self->fContent);
	}
	ret = poll;
	*out_sleep = min_sleep;
finish:
	TBrowserPane_LeaveProgress(self);
	TBrowserPane_UnlockUpdate(self);
	TBrowserPane_AWSUpdatePane(self);

	if (need_auto_reload) {
		TBrowser_PaneReload(TBrowserPane_Browser(self), self, self->fAutoReloadMode);
	}

	return ret;
}

void
TBrowserPane_AbortOne(TBrowserPane *self, slim_int in_flag, slim_bool in_renovate)
{
	self->fPaneFlag |= in_flag;
	if (in_flag & SLIM_PANE_ABORT_CONTENT)
		TBrowserPane_CloseNextContent(self, SLIM_PANE_CLOSENEXT_ABORT);

	if (self->fContent != slim_nil){
		if (in_flag & SLIM_PANE_ABORT_PAGEMAKE) {
			TNetDocChain_Abort(&self->fNetDocChain);
			TPageMaker_Abort((TPageMaker *)&self->fPageMakerStore);
			if (in_renovate) {
				/*
					TBrowserPane_PageMakerDone() destroys pending/tracking parameters of TPageLayout.
					Skip it because it will be called from TBrowserPane_TidyOne() immediately after.
				*/
			} else {
				TBrowserPane_PageMakerDone(self);
			}
		}
		if (in_flag & SLIM_PANE_ABORT_CONTENT) {
			TBrowserPane_AbortCurrentContent(self);
		}
		TPageDepot_Abort(&self->fPageDepot, in_flag);
	}

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	self->fRapidRenderingState = SLIM_PANE_RRSTATE_DORMANT;
	self->fNextBrowsingMode = self->fBrowsingMode;
#endif

	if (TBrowserPane_IsRePageMakeStarted(self)) {
		TBrowserPane_EndRePageMake(self, SLIM_PANE_REPAGEMAKE_STATE_ABORTED);
	}
}

void
TBrowserPane_Abort(TBrowserPane *self, slim_int in_flag)
{
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;

	if (!self)
		return;
	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	pane = self;
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_UP) {
			TBrowserPane_AbortOne(pane, in_flag, slim_false);
#ifdef SLIM_CONFIG_TICKCOUNT_DEBUG
			switch(pane->fPaneState) {
			case SLIM_PANE_STATE_WAIT_CONTENT:
				if (in_flag & SLIM_PANE_ABORT_CONTENT) {
					SLIM_PANE_SET_STATE(pane, SLIM_PANE_STATE_DORMANT);
				}
				break;
			case SLIM_PANE_STATE_WAIT_PAGEMAKE:
				if (in_flag & SLIM_PANE_ABORT_PAGEMAKE) {
					SLIM_PANE_SET_STATE(pane, SLIM_PANE_STATE_DORMANT);
				}
				break;
			}
#endif
		}
	}
}

void
TBrowserPane_DefaultInitContentRequest(TBrowserPane *self, TContentRequest *in_req)
{
	if (TBrowserWindow_WritingCacheIsInhibited(self->fBrowserWindow))
		in_req->fFlag |= SLIM_CONTENT_INHIBIT_WRITE_CACHE;

	if (TBrowserPane_SendCookie(self))
		in_req->fFlag &= ~SLIM_CONTENT_DISABLE_COOKIE;
	else
		in_req->fFlag |= SLIM_CONTENT_DISABLE_COOKIE;
	if (TBrowserPane_SendReferer(self))
		in_req->fFlag &= ~SLIM_CONTENT_DISABLE_REFERER;
	else
		in_req->fFlag |= SLIM_CONTENT_DISABLE_REFERER;
}

void
TBrowserPane_SetRequestPagePref(TBrowserPane *self)
{
	if (TBrowserWindow_SendCookie(self->fBrowserWindow))
		self->fPanePref.fFlag |= SLIM_PAGEPREF_FLAG_SEND_COOKIE;
	else
		self->fPanePref.fFlag &= ~SLIM_PAGEPREF_FLAG_SEND_COOKIE;
	if (TBrowserWindow_SendReferer(self->fBrowserWindow))
		self->fPanePref.fFlag |= SLIM_PAGEPREF_FLAG_SEND_REFERER;
	else
		self->fPanePref.fFlag &= ~SLIM_PAGEPREF_FLAG_SEND_REFERER;

	if (self->fClass->fSetRequestPagePrefProc) {
		(*self->fClass->fSetRequestPagePrefProc)(self);
	}
	if (self->fCurrentPanePrefAdjuster && self->fCurrentPanePrefAdjuster->fAdjustRequestPagePrefProc) {
		(*self->fCurrentPanePrefAdjuster->fAdjustRequestPagePrefProc)(self);
	}
}

void
TBrowserPane_InitContentRequest(TBrowserPane *self, TContentRequest *in_req)
{
	TBrowserPane_SetRequestPagePref(self);
	if (self->fClass->fInitContentRequestProc) {
		(*self->fClass->fInitContentRequestProc)(self, in_req);
	} else {
		TBrowserPane_DefaultInitContentRequest(self, in_req);
	}
}

void
TBrowserPane_AbortOnload(TBrowserPane *self)
{
	TBrowserPane *parent_pane;

	if (self->fParent == slim_nil || self->fFramePix == slim_pix_nil)
		return;

	parent_pane = self->fParent;
	if (self->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
		/* IFRAME */
		TPageDepot_AbortOnload(&parent_pane->fPageDepot, self);
	} else {
		/* FRAME */
		while(parent_pane != slim_nil) {
			if (parent_pane->fPaneFlag & SLIM_PANE_FRAMESET_ROOT) {
				TPageDepot_AbortOnload(&parent_pane->fPageDepot, self);
				break;
			}
			SLIM_ASSERT(parent_pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST);
			parent_pane = parent_pane->fParent;
		}
	}
}

void
TBrowserPane_Default_CloseNextContent(TBrowserPane *self, slim_int in_case)
{
	if (!self->fNextContent)
		return;

	TBrowserPane_NotifyNextContentState_Final(self);
		
	if (!(TContent_By(self->fNextContent) & SLIM_CONTENT_BY_DOCWRITE)){
		TBrowserWindow_DecrNextDocProgressCount(self->fBrowserWindow, self, self->fNextContent);
	}

	if(in_case != SLIM_PANE_CLOSENEXT_ROB)
		TContent_Abort(self->fNextContent);
	TContent_Close(self->fNextContent);
	self->fNextContent = slim_nil;
	self->fNextContentState = -1;
	TInvokerInfo_Initialize(&self->fNextContentInvokerInfo);
	self->fNextPanePrefAdjuster = slim_nil;
	if(self->fNextHistoryEntry){
		TBrowserHistory_AbortRequesting(TBrowserPane_History(self), self->fNextHistoryEntry);
		self->fNextHistoryEntry = slim_pix_nil;
	}
	TBrowserPane_ClearNextLocalParams(self);
	if (in_case != SLIM_PANE_CLOSENEXT_REPLACE)
		TBrowserPane_AbortOnload(self);
}

void
TBrowserPane_CloseNextContent(TBrowserPane *self, slim_int in_case)
{
	if (self->fClass->fCloseNextContentProc) {
		(*self->fClass->fCloseNextContentProc)(self, in_case);
	} else {
		TBrowserPane_Default_CloseNextContent(self, in_case);
	}
}

void
TBrowserPane_OpenNextContent(TBrowserPane *self, TContent in_content)
{
	TBrowserPane_CloseNextContent(self, SLIM_PANE_CLOSENEXT_REPLACE);
	self->fNextContent = in_content;
	/* copy PaneFlag independent on content */
	self->fNextFlag |= (self->fPaneFlag & (SLIM_PANE_IFRAMEROOT|SLIM_PANE_FRAMESCHEMA_APPLIED|SLIM_PANE_HAS_OWN_SPLITTER|SLIM_PANE_PSEUDO_FRAME));
	self->fNextContentState = -1; /* unknown */
	TInvokerInfo_Initialize(&self->fNextContentInvokerInfo);
	self->fNextPanePrefAdjuster = slim_nil;
	if (in_content && !(TContent_By(in_content) & SLIM_CONTENT_BY_DOCWRITE)) {
		TBrowserWindow_IncrNextDocProgressCount(self->fBrowserWindow, self, in_content);
		TBrowser_PostPaneState(self->fBrowserWindow->fApp, self, SLIM_BROWSER_PANESTATE_DOCSTART);
	}
	TBrowserPane_NotifyNextContentState(self);
}

void
TBrowserPane_ReplaceNextContent(TBrowserPane *self, TContent in_new_cont, slim_bool in_abort_old)
{
	TContent prev;
	prev = self->fNextContent;
	if(!prev){
		TBrowserPane_OpenNextContent(self, in_new_cont);
		return;
	}

	self->fNextContentState = -1; /* unknown */
	if (!(TContent_By(in_new_cont) & SLIM_CONTENT_BY_DOCWRITE))
		TBrowserWindow_IncrNextDocProgressCount(self->fBrowserWindow, self, in_new_cont);
	if (!(TContent_By(prev) & SLIM_CONTENT_BY_DOCWRITE)){
		TBrowserWindow_DecrNextDocProgressCount(self->fBrowserWindow, self, prev);
	}
	if(in_abort_old)
		TContent_Abort(prev);
	TContent_Close(prev);

	self->fNextContent = in_new_cont;
	TBrowserPane_NotifyNextContentState(self);
}

slim_bool
TBrowserPane_SetLocationX(TBrowserPane *self, TBrowserPane *in_src_pane, TContentRequest *in_req, slim_pix in_form_pix, TInvokerInfo *in_invoker_info)
{
	if (TBrowserWindow_IsViewerMode(self->fBrowserWindow)){
		TBrowserCommand_ViewerWindowSetLocation cmd;
		slim_memset(&cmd, 0, sizeof(TBrowserCommand_ViewerWindowSetLocation));
		cmd.fSrcPane = self;
		if (in_req->fURL) {
			cmd.fURL = URLString_NewUS(in_req->fURL);
		}
		cmd.fMethod = SLIM_CONTENT_METHOD_GET;
		cmd.fFromSystem = slim_false;
		return TBrowser_PostViewerWindowSetLocation(self->fClass->fBrowser, SLIM_BRWCMD_SUBTYPE_BY_SRCANCHOR, &cmd);
	} else {
		TBrowserPane_InitContentRequest(self, in_req);
		return TBrowser_PostSetLocation(self->fBrowserWindow->fApp, self, in_src_pane, in_req,
										in_form_pix, slim_pix_nil, in_invoker_info);
	}
}

slim_bool
TBrowserPane_OpenWindowX(TBrowserPane *self, TFixedString in_target_name, slim_int in_by, TContentRequest *in_req, slim_pix in_form_pix)
{
	TBrowserPane_InitContentRequest(self, in_req);
	return TBrowser_PostOpenWindow(self->fBrowserWindow->fApp,
			self, in_target_name, slim_nil, in_by, in_req, in_form_pix,
			slim_nil, slim_nil, slim_nil);
}

SLIM_API TBrowserPane *
TBrowserPane_NewWindow(TBrowserPane *self, TFixedString in_target_name, TFixedString in_feature, slim_int in_by)
{
	TBrowserWindow *window;
	TBrowserPane *pane;
	slim_char *feature;
	TAWSWindow ans;

	window = self->fBrowserWindow;
	pane = slim_nil;
	feature = in_feature ? TFixedString_Lock(in_feature) : slim_nil;
	SLIM_LOG_FUNCENTER(AWS, NewWindow, 0, ("%s", feature));
	ans = (*window->fAWSInterface->fNewWindowProc)(feature, &window);
	SLIM_LOG_FUNCEXIT(("ret=%d", ans));
	if (ans) {
		pane = window->fRootPane;
		pane->fOpener = self;
		pane->fNameStr = in_target_name ? FixedString_NewFS(in_target_name) : slim_nil;
#ifdef SLIM_CONFIG_LOOM
		pane->fNameStrUTF16 = slim_nil;
#endif
		if (in_by == SLIM_BRWCMD_OPEN_WINDOW_BY_SCRIPT) {
			if(TBrowserPane_OpenBlankPage(pane, slim_nil, SLIM_CONTENT_BY_SCRIPT|SLIM_CONTENT_BY_DOCWRITE))
				pane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
		}
	}
	if (in_feature)
		TFixedString_Unlock(in_feature);
	return pane;
}

slim_bool
TBrowserPane_RequestIsFragmentJump(TBrowserPane *self, TContentRequest *in_next)
{
	slim_int next_flag;
	TContent content;

	/* check general condition */
	if (!self->fContent || !in_next) {
		return slim_false;
	}

	next_flag = TContentRequest_Flag(in_next);
	content = self->fContent;

	if (MIMEInfo_IDIsWML(TContent_Class(content)->fMIMEInfoClass, TContent_ContentType(content))){
		/* check WML specific condition */
		if (!URLSchemeInfo_CompareURL(TContent_Class(content)->fURLSchemeInfoClass,
			TContent_URL(content), TContentRequest_URL(in_next), SLIM_URLSS_CMP_ALL)) {
			return slim_false;
		}
		if (next_flag & SLIM_CONTENT_BY_RELOAD){
			if ((next_flag & SLIM_CONTENT_CACHEMASK) != SLIM_CONTENT_CACHE_CACHEFIRST) {
				return slim_false;
			}
		}
		if (next_flag & SLIM_CONTENT_BY_REFRESH) {
			return slim_false;
		}
		if (!(next_flag & SLIM_CONTENT_BY_HISTORY) && 
			(next_flag & (SLIM_CONTENT_BY_USER | SLIM_CONTENT_BY_SCRIPT))) {
			if(!TContentRequest_Fragment(in_next)) {
				return slim_false;
			}
		}
		if ((next_flag & (SLIM_CONTENT_BY_HISTORYBACK|SLIM_CONTENT_BY_HISTORYFORW)) != 0 && (next_flag & SLIM_CONTENT_BY_USER)) {
			if (!TContentRequest_Fragment(in_next)) {
				return slim_false;
			}
		} 
		if ((next_flag & SLIM_CONTENT_CACHEMASK) == SLIM_CONTENT_CACHE_NOCACHE) {
			return slim_false;
		}
	} else {
		slim_bool check_post_data = slim_false;

		if((next_flag & SLIM_CONTENT_BY_HISTORYBACK) &&
		    !(self->fPaneFlag & SLIM_PANE_HISTORYBACK_RENOVATED)){
			self->fNextFlag |= SLIM_PANE_HISTORYBACK_RENOVATED;
			return slim_false;
		}

		if(!TURLString_EqualUS(TContent_URL(content), TContentRequest_URL(in_next)))
			return slim_false;
		if(!TContentRequest_Fragment(in_next))
			return slim_false;
		if(next_flag & SLIM_CONTENT_BY_RELOAD)
			return slim_false;
		if(TContentRequest_IsFormSubmit(in_next))
			return slim_false;
		if(next_flag & SLIM_CONTENT_BY_REFRESH) {
			if(TContentRequest_Fragment(*content)) {
				if(TString_EqualTS(TContentRequest_Fragment(*content), TContentRequest_Fragment(in_next))) {
					return slim_false;
				}
			}
		}
		if(TURLString_IsHTTP(TContent_URL(content)) || TURLString_IsHTTPS(TContent_URL(content))){
			if((next_flag & (SLIM_CONTENT_BY_HISTORYBACK|SLIM_CONTENT_BY_HISTORYFORW)) != 0){
				return slim_false;
			}

			/* BY_[INCLUSION, USER, FRAMESET, IFRAME, SCRIPT, EMBED] */
			if(TContentRequest_Method(in_next) == SLIM_CONTENT_METHOD_POST){
				if(TContent_Method(content) == SLIM_CONTENT_METHOD_GET){
					/* GET -> POST */
					return slim_false;
				}
				/* POST -> POST */
				check_post_data = slim_true;
			}else{
				/* GET -> GET or POST -> GET. do fragment jump */
				check_post_data = slim_false;
			}
			if(check_post_data){
				if((TContent_PostData(content) != slim_nil && TContentRequest_PostData(in_next) == slim_nil)
					|| (TContent_PostData(content) == slim_nil && TContentRequest_PostData(in_next) != slim_nil))
					return slim_false;
				if(TContent_PostData(content) != slim_nil){
					SLIM_ASSERT(TContentRequest_PostData(in_next) != slim_nil);
					if(!TPostData_Equal(TContent_PostData(content), TContentRequest_PostData(in_next)))
						return slim_false;
				}
			}
		}
	}
	return slim_true;
}

slim_bool
TBrowserPane_RestartPageMaker(TBrowserPane *self)
{
	TPageMakerClass *pmclass = self->fPageMakerStore.uPageMaker.fClass;

	TPageMaker_Abort(&self->fPageMakerStore.uPageMaker);
	self->fPageDepot.fFlag |= SLIM_DEPOT_ONLOAD_FIRED;
	TBrowserPane_PageMakerDone(self);
	TPageDepot_Abort(&self->fPageDepot, SLIM_PANE_ABORT_DEPOT);

	TPageMaker_Tidy(&self->fPageMakerStore.uPageMaker, SLIM_PANE_TIDY_RENOVATE);
	TPageLayout_Tidy(&self->fPageLayout);
	TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_RENOVATE);
	self->fFocusedEventTarget = slim_pix_nil;
	self->fLastFocusedEventTarget = slim_pix_nil;
	self->fBackupFocusedTarget = slim_pix_nil;
	self->fAutofocusTarget = slim_pix_nil;

	self->fPaneFlag &= ~(SLIM_PANE_STARTED|SLIM_PANE_ABORT_PAGEMAKE|SLIM_PANE_ABORT_DEPOT|SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE);

	if(!TPageDepot_Start(&self->fPageDepot, SLIM_DEPOT_RENOVATE)){
		return slim_false;
	}

	if(!TPageLayout_Start(&self->fPageLayout)){
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_NORMAL);
		return slim_false;
	}
	if(!TPageMaker_Start(&self->fPageMakerStore.uPageMaker, pmclass, TBrowserPane_NetDoc(self), self)){
		TPageLayout_Tidy(&self->fPageLayout);
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_NORMAL);
		return slim_false;
	}
	self->fPaneFlag |= SLIM_PANE_STARTED;
	self->fPaneFlag &= ~SLIM_PANE_PAGEMAKER_DONE;
	if (!self->fContent || !(TContent_By(self->fContent) & SLIM_CONTENT_BY_DOCWRITE))
		TBrowserWindow_IncrRootDocProgressCount(self->fBrowserWindow, self, slim_nil);
	SLIM_PANE_SET_STATE(self, SLIM_PANE_STATE_WAIT_PAGEMAKE);
	TPageDepot_NotifyStartDocument(&self->fPageDepot);
	return slim_true;
}

static slim_int
TBrowserPane_ChangeContent_FragmentJump(TBrowserPane *self, TContentRequest *in_req)
{
	TBrowserWindow *bw;
	slim_int left, top, index;
	slim_bool is_history, is_reload;
	iTContent *icontent;

	bw = self->fBrowserWindow;

	TBrowserHistory_Update(&bw->fHistory, self, in_req);

	/* replace fragment */
	if(!TContent_SetFragmentTS(self->fContent, TContentRequest_Fragment(in_req), TContentRequest_FragmentCharSet(in_req))){
		return SLIM_E_NOMEM;
	}

	icontent = TContent_Locate(self->fContent);
	/* replace BY flag */
	icontent->fRequestFlag &= (~SLIM_CONTENT_BYMASK |
								SLIM_CONTENT_BY_DOCWRITE |
								SLIM_CONTENT_BY_SCRIPT |
								SLIM_CONTENT_BY_EMBED |
								SLIM_CONTENT_BY_HISTORY);
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_HISTORY)
		icontent->fRequestFlag &= ~SLIM_CONTENT_BY_HISTORY;
	icontent->fRequestFlag |= TContentRequest_By(in_req);
	TContent_Unlocate(self->fContent);

	is_reload = (TContent_RequestFlag(self->fContent) & SLIM_CONTENT_BY_RELOAD);
	if (is_reload) {
		TBrowserHistory_RemoveDispensableFormValue(&bw->fHistory, self);
		is_history = slim_false;
	} else if (self->fNextHistoryEntry) {
		TBrowserHistory_Restore(&bw->fHistory, self);
		TBrowserHistory_RemoveDispensableFormValue(&bw->fHistory, self);
		self->fNextHistoryEntry = slim_pix_nil;
		is_history = slim_true;
	} else {
		SLIM_ASSERT(!(self->fPaneFlag & SLIM_PANE_NEWFRAME));
		TBrowserHistory_Add(&bw->fHistory, self);
		is_history = slim_false;
	}

	if (MIMEInfo_IDIsWML(TContent_MIMEInfoClass(self->fContent), TContent_ContentType(self->fContent))) {
		/* in WML, fragments change a current displaying card */
		self->fPaneFlag &= ~SLIM_PANE_ABORT_CONTENT;
		if (is_reload)
			TPageLayout_GetPendingParams(&self->fPageLayout, &left, &top, &index);
		else
			left = top = index = -1;
		TBrowserPane_RestartPageMaker(self);
		if (!is_history)
			TBrowserPane_PendingScrollAndFocus(self, left, top, index);
		TBrowserPane_TrackingTarget(self, -1, -1, -1);
		TPageLayout_ResetDelayedScroll(&self->fPageLayout);
		TBrowser_PostPaneState(TBrowserPane_Browser(self), self, SLIM_BROWSER_PANESTATE_DOCCHANGE);
	} else {
		TBrowser_PostPaneState(TBrowserPane_Browser(self), self, SLIM_BROWSER_PANESTATE_DOCCHANGE);
		TPageLayout_DoFragmentJump(&self->fPageLayout, is_history, slim_true);
	}

	return SLIM_E_OK;
}

static slim_bool
TBrowserPane_Restart(TBrowserPane *self, TI18NConvParam *in_i18n_conv_param, slim_bool in_by_reload)
{
	TContentDeterminer *dtmn;
	TI18NConverter i18n_conv;

	TBrowserPane_SetPagePref(self);

	self->fPaneFlag &= ~SLIM_PANE_WAITING_CHANGE_I18NPARAM;
	if (!TPageDepot_Start(&self->fPageDepot, SLIM_DEPOT_RENOVATE))
		return slim_false;
	if (!TPageLayout_Start(&self->fPageLayout)) {
		TPageDepot_Tidy(&self->fPageDepot, SLIM_DEPOT_NORMAL);
		return slim_false;
	}
	TNetDocChain_RestartProcessor(&self->fNetDocChain, in_by_reload);

	if (in_i18n_conv_param) {
		dtmn = &self->fNetDocChain.fLastNetDoc->fContentParserStore.uContentParser.fContentDeterminer;
		TContentDeterminer_SetI18NConvParam(dtmn, in_i18n_conv_param);
		TContentDeterminer_SkipMIMETypeProcess(dtmn);
		TContentDeterminer_Progress(dtmn);
		TContentDeterminer_InitI18NConverter(dtmn, &i18n_conv);
		TNetDocChain_SetI18NConvParam(&self->fNetDocChain, &i18n_conv);
	}

	self->fPaneFlag |= SLIM_PANE_STARTED;
	self->fPaneFlag &= ~SLIM_PANE_PAGEMAKER_DONE;
	if (!self->fContent || !(TContent_By(self->fContent) & SLIM_CONTENT_BY_DOCWRITE))
		TBrowserWindow_IncrRootDocProgressCount(self->fBrowserWindow, self, slim_nil);
	SLIM_PANE_SET_STATE(self, SLIM_PANE_STATE_WAIT_PAGEMAKE);

	TBrowser_PostFrameSetState(TBrowserPane_Browser(self), self,
		in_by_reload ? SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED : SLIM_BROWSER_FRAMESTATE_RENOVATED);
	if (TBrowserPane_IsSelectablePane(self))
		TBrowser_PostFrameSetState(TBrowserPane_Browser(self), self, SLIM_BROWSER_FRAMESTATE_WITHOUT_FRAME);

	if (in_by_reload || in_i18n_conv_param)
		TPageLayout_ResetDelayedScroll(&self->fPageLayout);
	TPageDepot_NotifyStartDocument(&self->fPageDepot);
	return slim_true;
}

slim_int
TBrowserPane_RequestFrame(TBrowserPane *self, TBrowserPane *in_frame_pane,
						  slim_int in_req_flag, TURLString in_url, slim_int in_chset,
						  slim_int in_margin_width, slim_int in_margin_height, slim_int in_scrolling)
{
	TContentDeterminer *dtmn;
	TI18NConvParam *i18n_conv_param;
	slim_int err = SLIM_E_NOTFOUND;

	if (!(in_frame_pane->fPaneFlag & SLIM_PANE_NEWFRAME)) {
		if (self->fPaneFlag & SLIM_PANE_CONTENT_BY_RENOVATING) {
			SLIM_ASSERT(in_frame_pane->fPaneFlag & SLIM_PANE_CONTENT_BY_RENOVATING);
			if (in_frame_pane->fPaneFlag & SLIM_PANE_WAITING_CHANGE_I18NPARAM) {
				dtmn = &self->fNetDocChain.fLastNetDoc->fContentParserStore.uContentParser.fContentDeterminer;
				i18n_conv_param = TContentDeterminer_I18NConvParam(dtmn);
			} else {
				i18n_conv_param = slim_nil;
			}
			if (TBrowserPane_Restart(in_frame_pane, i18n_conv_param, slim_false /* renovate */)) {
				TBrowserPane_SetMarginAndScrolling(in_frame_pane, in_margin_width, in_margin_height, in_scrolling);
				err = SLIM_E_OK;
			} else {
				err = SLIM_E_NOMEM;
			}
		} else {
			in_frame_pane->fPaneFlag &= ~SLIM_PANE_CONTENT_BY_RENOVATING;
			if (self->fContent && (TContent_By(self->fContent) & SLIM_CONTENT_BY_RELOAD)) {
				err = TBrowserPane_Reload(in_frame_pane, self, in_req_flag, slim_nil /* invoker_info */, slim_true /* frame */);
				if (err != SLIM_E_OK && err != SLIM_E_NOMEM) {
					err = SLIM_E_GENERIC;
				}
			}
		}
	} else if (in_req_flag & SLIM_CONTENT_BY_HISTORY) {
		err = TBrowserHistory_RequestFrameContent(TBrowserPane_History(self),
			in_frame_pane, in_req_flag, &self->fCurrentContentInvokerInfo);
	}
	return err;
}

slim_int
TBrowserPane_RequestContent(TBrowserPane *self, TContentRequest *in_req, TInvokerInfo *in_invoker_info,
							slim_pix in_history_entry_pix, slim_bool *out_opened)
{
	slim_int err;
	TContent content;
	TPageMaker *pagemaker;
	TPageMakerClass *pmaker_class;

	if (out_opened)
		*out_opened = slim_false;

	if (in_history_entry_pix) {
		SLIM_ASSERT((TContentRequest_By(in_req) & SLIM_CONTENT_BY_HISTORY) != SLIM_FLAG_NONE);
		TBrowserPane_SetNextHistoryEntry(self, in_history_entry_pix);
	}

	pagemaker = &self->fPageMakerStore.uPageMaker;
	pmaker_class = (pagemaker->fClass) ? pagemaker->fClass : &self->fClass->fBrowser->fHTMLPageMakerClass.fBase;
	if (pmaker_class->fNotifyChangeContentProc) {
		slim_bool need_req = slim_false;
		err = (*pmaker_class->fNotifyChangeContentProc)(pagemaker, self,
			in_req, in_invoker_info, &need_req);
		if (err == SLIM_E_NOMEM || !need_req)
			goto exit;
	}

	if (TContentRequest_IsFragmentJump(in_req)) {
		err = TBrowserPane_ChangeContent_FragmentJump(self, in_req);
		if (err == SLIM_E_OK)
			return SLIM_E_OK;
	} else {
		if (self->fClass->fRequestContentProc)
			err = (*self->fClass->fRequestContentProc)(self, in_req, &content);
		else
			err = Content_Open(self->fClass->fContentClass, in_req, &content);
		if (err == SLIM_E_OK) {
			if (TContent_By(content) & SLIM_CONTENT_BY_ALTLINK)
				TNetDocChain_Abort(&self->fNetDocChain);
			TBrowserPane_AbortOne(self, SLIM_PANE_ABORT_CONTENT, slim_false);
			TBrowserPane_OpenNextContent(self, content);
			TInvokerInfo_Duplicate(&self->fNextContentInvokerInfo, in_invoker_info);
			if (out_opened)
				*out_opened = slim_true;
			return SLIM_E_OK;
		} else if (err != SLIM_E_NOMEM && (self->fPaneFlag & SLIM_PANE_NEWFRAME)) {
			if (TBrowserPane_OpenBlankPage(self, slim_nil, SLIM_CONTENT_BY_DOCWRITE)) {
				self->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
				if (out_opened)
					*out_opened = slim_true;
			}
		}
	}

	/* SLIM_E_NOMEM, SLIM_E_INVAL */
	TBrowser_PostContentError(self->fBrowserWindow->fApp, self, err, -1, TContentRequest_URL(in_req),
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
		TContentRequest_By(in_req), slim_false, slim_true,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
		TContentRequest_By(in_req), slim_false, slim_true);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */

exit:
	if (in_history_entry_pix)
		TBrowserPane_SetNextHistoryEntry(self, slim_pix_nil);
	return err;
}

slim_int
TBrowserPane_Reload(TBrowserPane *self, TBrowserPane *in_src_pane, slim_int in_flag, TInvokerInfo *in_invoker_info, slim_bool in_is_frame)
{
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	TContentRequest req;
	iTContent *icont;
	slim_int err, dir;
	slim_bool result = slim_true;

	in_flag |= SLIM_CONTENT_BY_RELOAD;
	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP)) {
			break;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);

		if (dir == SLIM_UP) {
			continue;
		}
		pane->fPaneFlag &= ~SLIM_PANE_CONTENT_BY_RENOVATING;
		if (pane->fContent) {
			if ((TContent_By(pane->fContent) & SLIM_CONTENT_BY_DOCWRITE)) {
				icont = TContent_Locate(pane->fContent);
				icont->fRequestFlag |= SLIM_CONTENT_BY_RELOAD;
				TContent_Unlocate(pane->fContent);
				if (in_is_frame) {
					if (!TBrowserPane_Restart(pane, slim_nil, slim_true /* reload */)) {
						return SLIM_E_NOMEM;
					}
				} else {
					/* re-parse page */
					TContent content;
				
					content = TContent_Duplicate(pane->fContent);
					if (!content) {
						return SLIM_E_NOMEM;
					}
					TBrowserPane_OpenNextContent(pane, content);
				}
				TBrowserPaneTraverse_SkipDescendants(&trav);
			} else {
				/* request page */
				err = TContentRequest_InitializeByContent(&req, in_flag, pane->fContent);
				if (err == SLIM_E_NOMEM) {
					return SLIM_E_NOMEM;
				}
				if (err != SLIM_E_OK) {
					/* SLIM_E_INVAL */
					result = slim_false;
				}
				result = TBrowserPane_SetLocationX(pane, in_src_pane, &req, slim_pix_nil, in_invoker_info) && result;
				TContentRequest_Finalize(&req);
				TBrowserPaneTraverse_SkipDescendants(&trav);
			}
		}
	}
	if (!result) {
		return SLIM_E_INVAL;
	}
	return SLIM_E_OK;
}

slim_bool
TBrowserPane_FireUnloadEvent(TBrowserPane *self, TPageEvent *in_event)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	slim_int dir;
	slim_int descendants;
	TPageEvent event;
	TPageEditor *editor;
	slim_pix pix;

	SLIM_ASSERT(in_event->u.Unload.fFiredBy == SLIM_PAGEEVENT_UNLOAD_BY_CHANGECONTENT ||
		in_event->u.Unload.fFiredBy == SLIM_PAGEEVENT_UNLOAD_BY_HISTORY ||
		in_event->u.Unload.fFiredBy == SLIM_PAGEEVENT_UNLOAD_BY_CLOSEWINDOW);

	descendants = 0;
	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			if (!(pane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) &&
				(pane->fPaneFlag & SLIM_PANE_STARTED)) {
				editor = TBrowserPane_PageEditor(pane);
				pix = TPageEditor_Root(editor);
				if (pix)
					pix = TPageEditor_FirstChild(editor, pix);
				if (pix)
					descendants++;
			}
		}
	}
	if (descendants == 0) {
		/* Ugh!: If fired many times... */
		self->fPaneFlag |= SLIM_PANE_UNLOAD_DONE;
		return slim_false;
	}

	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			if (!(pane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) &&
				(pane->fPaneFlag & SLIM_PANE_STARTED)) {
				editor = TBrowserPane_PageEditor(pane);
				pix = TPageEditor_Root(editor);
				if (pix)
					pix = TPageEditor_FirstChild(editor, pix);
				if (pix) {
					event = *in_event;
					event.u.Unload.fTarget = pix; /* body or frameset element */
					event.u.Unload.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_UNLOAD];
					event.u.Unload.fCurrentFlag = event.u.Object.fEventType->fFlag;
					event.u.Unload.fTargetPane = self;
					if (self == pane)
						event.u.Unload.fDescendants = descendants;
					pane->fPaneFlag |= SLIM_PANE_UNLOAD_FIRED;
					TPageDepot_RegisterEventX(TPageEditor_PageDepot(editor), &event, slim_pix_nil, slim_true);
				}
			}
		}
	}
	SLIM_ASSERT(self->fPaneFlag & SLIM_PANE_UNLOAD_FIRED);
	return slim_true;
}

slim_int
TBrowserPane_ChangeContent(TBrowserPane *self, TNetDocEvaluator *in_evaluator)
{
	slim_int content_type, content_by;
	TBrowserWindow *bw;
	TPageEvent event;
	slim_bool is_newframe;
	slim_pix pix;

	if (self->fNextContent == slim_nil)
		return SLIM_E_GENERIC;
	content_type = TContent_ContentType(self->fNextContent);
	SLIM_ASSERT(content_type != SLIM_MIME_UNCERTAIN && content_type != SLIM_MIME_UNKNOWN);
	content_by = TContent_By(self->fNextContent);
	SLIM_ASSERT(in_evaluator != slim_nil);

	if (TContent_IsError(self->fNextContent) &&
	    TContent_ErrorCode(self->fNextContent) == SLIM_CONTENT_E_NO_CONTENT){
		/* no content error is posted in TContent */
		TBrowserPane_CloseNextContent(self, SLIM_PANE_CLOSENEXT_NO_CONT);
		SLIM_PANE_SET_STATE(self, SLIM_PANE_STATE_DORMANT);
		return SLIM_E_GENERIC;
	}

	bw = self->fBrowserWindow;

again:
	switch(self->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)){
	case SLIM_FLAG_NONE:
		slim_memset(&event, 0, sizeof(TPageEvent));
		event.u.Unload.fFiredBy = SLIM_PAGEEVENT_UNLOAD_BY_CHANGECONTENT;
		TBrowserPane_FireUnloadEvent(self, &event);
		SLIM_ASSERT(self->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED));
		goto again;
	case SLIM_PANE_UNLOAD_FIRED:
		return SLIM_E_WOULDBLOCK;
	case (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED):
		self->fPaneFlag &= ~SLIM_PANE_UNLOAD_FIRED;
		/* to process SETLOCATION command posted from unload event listener */
		return SLIM_E_WOULDBLOCK;
	case SLIM_PANE_UNLOAD_DONE:
		break;
	}

	TBrowserHistory_Update(&bw->fHistory, self, slim_nil);

	is_newframe = (self->fPaneFlag & SLIM_PANE_NEWFRAME);

	if (!(self->fNextFlag & SLIM_PANE_WINDOW_OPENED)) {
		if (TContent_IsKeepingReloaded(self->fNextContent)) {
			TBrowserPane_Tidy(self, SLIM_PANE_TIDY_RELOAD);
		} else {
			TBrowserPane_Tidy(self, SLIM_PANE_TIDY_CHANGECONTENT);
		}
	}

	/* next to current */
	self->fContent = self->fNextContent;
	self->fNextContent = slim_nil;
	self->fCurrentContentState = self->fNextContentState;
	self->fNextContentState = -1;
	TInvokerInfo_Duplicate(&self->fCurrentContentInvokerInfo, &self->fNextContentInvokerInfo);
	TInvokerInfo_Initialize(&self->fNextContentInvokerInfo);
	if ((TContent_By(self->fContent) & SLIM_CONTENT_BY_RELOAD) == SLIM_FLAG_NONE) {
		self->fCurrentPanePrefAdjuster = self->fNextPanePrefAdjuster;
		self->fNextPanePrefAdjuster = slim_nil;
	} 
	if (!(content_by & SLIM_CONTENT_BY_SCRIPT))
		self->fPaneFlag &= ~SLIM_PANE_SCRIPT_STOPPED;/* enable JavaScript again */
#ifdef CR_REMOVE_POST_REQUEST_IN_HISTORY
	else		
		bw->fHistory.fCurrentEntry = TBrowserHistory_MoveCurrentPosition(&bw->fHistory, -1, slim_true );
	
#endif /* CR_REMOVE_POST_REQUEST_IN_HISTORY*/

		


	if (self->fParent && (self->fParent->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))
		self->fPaneFlag |= SLIM_PANE_SCRIPT_STOPPED;
	self->fPaneFlag = (self->fPaneFlag & (SLIM_PANE_SCRIPT_STOPPED)) | self->fNextFlag | SLIM_PANE_PAGEMAKER_DONE;
	self->fNextFlag = SLIM_FLAG_NONE;
	pix = self->fCurrentLocalParams;
	self->fCurrentLocalParams = self->fNextLocalParams;
	self->fNextLocalParams = pix;

	if (self->fNextHistoryEntry) {
		TBrowserHistory_Restore(&bw->fHistory, self);
		TBrowserHistory_RemoveDispensableFormValue(&bw->fHistory, self);
	} else if (self->fContent && (TContent_By(self->fContent) & SLIM_CONTENT_BY_RELOAD)) {
		TBrowserHistory_RemoveDispensableFormValue(&bw->fHistory, self);
	} else if (!is_newframe && self->fContent) {
		TBrowserHistory_Add(&bw->fHistory, self);
	}
	self->fNextHistoryEntry = slim_pix_nil;

#ifdef SLIM_CONFIG_USE_TINYHTML
	TBrowserPane_SelectBrowsingMode(self);
#endif
	TBrowserPane_SetPagePref(self);

	/* start page */
	if (!TBrowserPane_Start(self, in_evaluator)){
		TBrowserPane_AbortCurrentContent(self);
		SLIM_PANE_SET_STATE(self, SLIM_PANE_STATE_DORMANT);
		return SLIM_E_GENERIC;
	}
	TBrowser_PostPaneState(TBrowserPane_Browser(self), self, SLIM_BROWSER_PANESTATE_DOCCHANGE);
	TBrowser_PostFrameSetState(TBrowserPane_Browser(self), self, SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED);
	if (TBrowserPane_IsSelectablePane(self))
		TBrowser_PostFrameSetState(TBrowserPane_Browser(self), self, SLIM_BROWSER_FRAMESTATE_WITHOUT_FRAME);

	/* this timing is most likely memory is available, try to recover reserved memory
	 * if fail, ignore
	 */
	if (self->fBrowserWindow->fRootPane == self &&
		TBrowserPane_Browser(self)->fMemoryCrisisReserve == slim_nil) {
		TBrowserPane_Browser(self)->fMemoryCrisisReserve 
			= slim_handle_alloc(SLIM_CONFIG_BROWSER_MEMORY_CRISIS_RESERVE);
	}
	SLIM_PANE_SET_STATE(self, SLIM_PANE_STATE_WAIT_PAGEMAKE);
	return SLIM_E_OK;
}

slim_bool
TBrowserPane_Resize(TBrowserPane *self)
{
	SLIM_PANE_START_COUNT(self, SLIM_PANE_MODULE_LAYOUT);
#ifdef SLIM_CONFIG_USE_PLATE
	if (TBrowserWindow_IsPlateMode(self->fBrowserWindow) &&
		TBrowserWindow_RootPane(self->fBrowserWindow) == self) {
		TPWSContext_NotifyPaneResize(self->fBrowserWindow->fPlateWindowContext, self->fBrowserWindow, self);
		if (self->fBrowserWindow->fSelectedPane == slim_nil) {
			TPageLayout_Resize(&self->fPageLayout);
		}
		TPWSContext_NotifyPaneRevalidate(self->fBrowserWindow->fPlateWindowContext, self->fBrowserWindow, self);
	} else {
		TPageLayout_Resize(&self->fPageLayout);
	}
#else
	TPageLayout_Resize(&self->fPageLayout);
#endif
	SLIM_PANE_END_COUNT(self, SLIM_PANE_MODULE_LAYOUT);
	return slim_true;
}

slim_bool
TBrowserPane_IsDescendantPane(TBrowserPane *self, TBrowserPane *in_pane)
{
	TBrowserPane *pane;

	if (in_pane == slim_nil)
		return slim_false;
	pane = self;
	while (pane != slim_nil) {
		if (pane == in_pane)
			return slim_true;
		pane = pane->fParent;
	}
	return slim_false;
}

slim_bool
TBrowserPane_IsSelectablePane(TBrowserPane *self)
{
	TBrowser *browser;
	TNetDoc *netdoc;
	TContentParser *parser;

	if (TBrowserPane_IsFrameSet(self)
		|| self->fContent == slim_nil
		|| (self->fPaneFlag & SLIM_PANE_WAITING_REUSE))
		return slim_false;
	browser = TBrowserPane_Browser(self);
	netdoc = TBrowserPane_NetDoc(self);
	if (netdoc == slim_nil)
		return slim_false;
	parser = (TContentParser *)&netdoc->fContentParserStore;
	if (parser->fClass == slim_nil)
		return slim_false;
#ifdef SLIM_CONFIG_USE_TINYHTML
	if (parser->fClass == &browser->fHybridHTMLParserClass.fBase)
		return slim_false;	/* not started */
#endif

	if (parser->fClass != &browser->fTextHTMLParserClass.fBase
#ifdef SLIM_CONFIG_USE_TINYHTML
		&& parser->fClass != &browser->fTinyHTMLParserClass.fBase.fBase
#endif
		)
		return slim_true;	/* WML, SMIL, text, image, plugin, etc. */
	if (netdoc->fContentParserStore.uTextHTMLParser.fFlag & SLIM_HTML_PARSER_FLAG_WITHOUT_FRAME)
		return slim_true;	/* HTML without FRAMESET */
	return slim_false;	/* HTML with FRAMESET or uncertain */
}

slim_bool
TBrowserPane_NonClientAreaRect(TBrowserPane *self, TRect *out_r)
{
	slim_bool ok;

	/* the rectangle of non-client area based on the client area's coordinates */
	ok = TBrowserPane_AWSGetPanePosition(self, self,
		SLIM_AWS_PANEPOS_TARGET_FRAMERECT,
		&out_r->fX, &out_r->fY);
	if (!ok)
		return slim_false;
	ok = TBrowserPane_AWSGetPanePosition(self, self,
		SLIM_AWS_PANEPOS_TARGET_RIGHT|SLIM_AWS_PANEPOS_TARGET_BOTTOM|
		SLIM_AWS_PANEPOS_TARGET_FRAMERECT|SLIM_AWS_PANEPOS_BASE_FRAMERECT,
		&out_r->fWidth, &out_r->fHeight);
	return ok;
}

slim_bool
TBrowserPane_Default_TransCoordToParentPane(TBrowserPane *self, TRect *inout_r)
{
	TBrowserPane *parent_pane;
	TPageOutline *outline;
	TPageEditor *editor;
	TOutlineItem_Element *item;
	TEditorItem *inline_item, *iframe;
	slim_int dx, dy, rdx, rdy;
	slim_pix element_pix, inline_pix;

	parent_pane = self->fParent;
	if (self->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
		if (self->fFramePix == slim_pix_nil)
			return slim_false;
		outline = TBrowserPane_PageOutline(parent_pane);
		editor = TBrowserPane_PageEditor(parent_pane);
		item = TPageOutline_LocateItem(outline, self->fFramePix);
		element_pix = item->fEditorElement;
		TPageOutline_UnlocateItem(outline, self->fFramePix);
		if (element_pix == slim_pix_nil)
			return slim_false;
		inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
		if (inline_pix == slim_pix_nil)
			return slim_false;
		if (!TBrowserPane_AWSGetPanePosition(self, self, SLIM_AWS_PANEPOS_TARGET_FRAMERECT, &dx, &dy)) {
			dx = dy = 0;
		}
		inline_item = TPageEditor_LocateItem(editor, inline_pix);
		iframe = TPageEditor_LocateItem(editor, inline_item->uInline.fParagraphItem);
		dx += iframe->uReplaced.fRect.fX + iframe->uReplaced.fInnerRect.fX;
		dy += iframe->uReplaced.fRect.fY + iframe->uReplaced.fInnerRect.fY;
		TPageEditor_InlineRelativeOffsetToParagraph(editor, inline_pix, &rdx, &rdy);
		dx += rdx; dy += rdy;
		TPageEditor_TransCoordToDoc(editor, TPageEditor_ParentItem(editor, inline_item->uInline.fParagraphItem), &dx, &dy);
		TPageEditor_UnlocateItem(editor, inline_item->uInline.fParagraphItem);
		TPageEditor_UnlocateItem(editor, inline_pix);
		dx -= parent_pane->fPageLayout.fDisplayLeft;
		dy -= parent_pane->fPageLayout.fDisplayTop;
		TRect_Offset(inout_r, dx, dy);
		return slim_true;
	} else {
		if (TBrowserPane_AWSGetPanePosition(self, self->fParent, SLIM_FLAG_NONE, &dx, &dy)) {
			TRect_Offset(inout_r, dx, dy);
			return slim_true;
		}
		return slim_false;
	}
}

slim_bool
TBrowserPane_TransCoordToParentPane(TBrowserPane *self, TRect *inout_r)
{
	if (self->fClass->fTransCoordToParentPaneProc)
		return (*self->fClass->fTransCoordToParentPaneProc)(self, inout_r);
	else
		return TBrowserPane_Default_TransCoordToParentPane(self, inout_r);
}

slim_bool
TBrowserPane_ScrollAmountIntoView(TBrowserPane *self, TBrowserPane *in_target_pane, TRect *in_r,
								  slim_int *out_dx, slim_int *out_dy)
{
	TBrowserPane *pane, *sel_pane;
	TRect r, rr, cr;
	slim_int w, h, vw, vh;
	slim_bool has_valid_rect, no_invalid;

	*out_dx = *out_dy = 0;
	if (self->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_FRAMESET_NEST|SLIM_PANE_WAITING_REUSE))
		return slim_true;
	if (!TBrowserPane_IsStarted(self))
		return slim_false;

	if (in_r) {
		TRect_SetRect(&r, in_r);
		TRect_Offset(&r, -in_target_pane->fPageLayout.fDisplayLeft, -in_target_pane->fPageLayout.fDisplayTop);
		has_valid_rect = slim_true;
	} else {
		has_valid_rect = slim_false;
	}

	sel_pane = TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(self));
	w = TPageLayout_ContentWidth(&self->fPageLayout);
	h = TPageLayout_ContentHeight(&self->fPageLayout);
	no_invalid = slim_true;
	pane = in_target_pane;
	while (pane != self) {
		if (pane->fParent == slim_nil || pane == sel_pane)
			return no_invalid;
		if (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
			has_valid_rect = slim_false;
		} else {
			vw = TPageLayout_ContentWidth(&pane->fPageLayout);
			vh = TPageLayout_ContentHeight(&pane->fPageLayout);
			TRect_SetXYWH(&rr, 0, 0, vw, vh);
			if (!TBrowserPane_NonClientAreaRect(pane, &cr)) {
				TRect_SetXYWH(&cr, 0, 0, vw, vh);
			}
			if (!has_valid_rect || !TRect_IntersectRect(&rr, &r, &rr)) {
				if (cr.fWidth <= w) {
					r.fX = cr.fX;
					r.fWidth = cr.fWidth;
				} else {
					r.fX = 0;
					r.fWidth = vw;
				}
				if (cr.fHeight <= h) {
					r.fY = cr.fY;
					r.fHeight = cr.fHeight;
				} else {
					r.fY = 0;
					r.fHeight = vh;
				}
			} else {
				if (cr.fWidth <= w) {
					r.fX = cr.fX;
					r.fWidth = cr.fWidth;
				} else if (vw <= w) {
					r.fX = 0;
					r.fWidth = vw;
				} else {
					r.fX = rr.fX;
					r.fWidth = rr.fWidth;
				}
				if (cr.fHeight <= h) {
					r.fY = cr.fY;
					r.fHeight = cr.fHeight;
				} else if (vh <= h) {
					r.fY = 0;
					r.fHeight = vh;
				} else {
					r.fY = rr.fY;
					r.fHeight = rr.fHeight;
				}
			}
			has_valid_rect = TBrowserPane_TransCoordToParentPane(pane, &r);
			if (!has_valid_rect)
				no_invalid = slim_false;
		}
		pane = pane->fParent;
	}
	if (has_valid_rect) {
		TRect_Offset(&r, self->fPageLayout.fDisplayLeft, self->fPageLayout.fDisplayTop);
		TPageLayout_CalcScrollAmountToRect(&self->fPageLayout, &r, out_dx, out_dy);
	}
	return no_invalid;
}

slim_bool
TBrowserPane_WindowViewRect(TBrowserPane *self, TRect *out_view_r)
{
	TBrowserPane *pane, *sel_pane;
	TRect r, rr;
	TPageLayout *layout;
	slim_int x, y, dx, dy;
	slim_bool is_in_view = slim_true;

	layout = &self->fPageLayout;
	TPageLayout_ContentRect(layout, &r);
	sel_pane = TBrowserWindow_SelectedPane(TBrowserPane_BrowserWindow(self));
	pane = self;
	dx = dy = 0;
	for (;;) {
		if (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE) {
			is_in_view = slim_false;
			break;
		}
		if (pane->fParent == slim_nil || pane == sel_pane)
			break;
		x = r.fX;
		y = r.fY;
		if (!TBrowserPane_TransCoordToParentPane(pane, &r)) {
			is_in_view = slim_false;
			break;
		}
		dx += r.fX - x;
		dy += r.fY - y;
		pane = pane->fParent;
		TPageLayout_ContentRect(&pane->fPageLayout, &rr);
		if (!TRect_IntersectRect(&rr, &r, &rr)) {
			is_in_view = slim_false;
			break;
		}
		TRect_SetRect(&r, &rr);
	}
	TRect_Offset(&r, -dx, -dy);
	TRect_SetRect(out_view_r, &r);
	return is_in_view;
}

slim_bool
TBrowserPane_NotifyFrameSetState(TBrowserPane *self, slim_bool in_with_frame)
{
	TBrowserWindow *window;
	TBrowserPane *focused_pane, *selected_pane;

	window = self->fBrowserWindow;
	if (window->fPendingSelectedPane == self) {
		SLIM_ASSERT(window->fSelectedPane == slim_nil);
		window->fPendingSelectedPane = slim_nil;
		if (!in_with_frame)
			TBrowserWindow_SelectPane(window, self);
	}
	if (in_with_frame && window->fSelectedPane == self)
		TBrowserWindow_SelectPane(window, slim_nil);	/* deselect automatically */

	focused_pane = window->fFocusedPane;
	selected_pane = window->fSelectedPane;
	if (!in_with_frame && (selected_pane == slim_nil || TBrowserPane_IsDescendantPane(self, selected_pane))) {
		if (focused_pane == slim_nil || !TBrowserPane_IsSelectablePane(focused_pane)
			|| (selected_pane && !TBrowserPane_IsDescendantPane(focused_pane, selected_pane))) {
			TBrowserWindow_SetFocus(window, self, self->fFocusedEventTarget);
		}
	}
	if (!TBrowser_PostFrameSetState(TBrowserPane_Browser(self), self,
		in_with_frame ? SLIM_BROWSER_FRAMESTATE_NEED_SPLIT : SLIM_BROWSER_FRAMESTATE_WITHOUT_FRAME))
		return slim_false;
	return slim_true;
}

void
TBrowserPane_CurrentScroll(TBrowserPane *self, slim_int *out_x, slim_int *out_y)
{
	if (out_x)
		*out_x = self->fPageLayout.fDisplayLeft;
	if (out_y)
		*out_y = self->fPageLayout.fDisplayTop;
}

#ifdef STB_PATCHES_141
slim_bool
TBrowserPane_ScrollBy(TBrowserPane *self, slim_int in_dx, slim_int in_dy)
{
#ifdef USE_TIMING
    slim_bool ret;
getSTARTSCROLL();
    ret = TPageLayout_ScrollBy(&self->fPageLayout, in_dx, in_dy);
getENDSCROLL();
    return ret;
#else
	return TPageLayout_ScrollBy(&self->fPageLayout, in_dx, in_dy);
#endif
}

slim_bool
TBrowserPane_ScrollTo(TBrowserPane *self, slim_int in_x, slim_int in_y)
{
#ifdef USE_TIMING
    slim_bool ret;
getSTARTSCROLL();
    ret = TPageLayout_ScrollTo(&self->fPageLayout, in_x, in_y);
getENDSCROLL();
    return ret;
#else
	return TPageLayout_ScrollTo(&self->fPageLayout, in_x, in_y);
#endif
}

#else /*STB_PATCHES_141*/

slim_bool
TBrowserPane_ScrollBy(TBrowserPane *self, slim_int in_dx, slim_int in_dy)
{
	return TPageLayout_ScrollBy(&self->fPageLayout, in_dx, in_dy);
}

slim_bool
TBrowserPane_ScrollTo(TBrowserPane *self, slim_int in_x, slim_int in_y)
{
	return TPageLayout_ScrollTo(&self->fPageLayout, in_x, in_y);
}
#endif /*STB_PATCHES_141*/

void
TBrowserPane_PendingScrollAndFocus(TBrowserPane *self, slim_int in_x, slim_int in_y, slim_int in_index)
{
	TPageLayout_PendingScrollAndFocus(&self->fPageLayout, in_x, in_y, in_index);
}

void
TBrowserPane_TrackingTarget(TBrowserPane *self, slim_int in_x, slim_int in_y, slim_int in_offset)
{
	TPageLayout_TrackingTarget(&self->fPageLayout, in_x, in_y, in_offset);
}

SLIM_API TURLString
TBrowserPane_URL(TBrowserPane *self)
{
	if (self->fContent)
		return TContent_URL(self->fContent);
	return slim_nil;
}

slim_int
TBrowserPane_CacheMode(TBrowserPane *self)
{
	if (self->fContent)
		return TContent_CacheMode(self->fContent);
	return SLIM_FLAG_NONE;
}

slim_int
TBrowserPane_By(TBrowserPane *self)
{
	if (self->fContent)
		return TContent_By(self->fContent);
	return SLIM_FLAG_NONE;
}

TBrowserPane *
TBrowserPane_FindReusableChildPane(TBrowserPane *self, slim_pix in_page_frame_pix)
{
	TBrowserPane *pane;
	TPageFrameBase *page_frame;
	slim_bool iframe;

	page_frame = TPageDepot_LocateItem(TBrowserPane_PageDepot(self), in_page_frame_pix);
	iframe = page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME;
	TPageDepot_UnlocateItem(TBrowserPane_PageDepot(self), in_page_frame_pix);

	pane = self->fFirstChild;
	while (pane) {
		if ((pane->fPaneFlag & SLIM_PANE_WAITING_REUSE) && pane->fPageFramePix == slim_pix_nil) {
			SLIM_ASSERT((pane->fPaneFlag & (SLIM_PANE_FRAMESET_NEST|SLIM_PANE_DUMMYPANE)) == SLIM_FLAG_NONE);
			if (iframe) {
				if (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
					break;
				} else {
					/* try frame -> iframe */
					if ((pane->fPaneFlag & SLIM_PANE_HAS_OWN_SPLITTER)
						&& TBrowserPane_AWSChangeChildPaneType(self, pane, slim_true /* inside pane */)) {
						pane->fPaneFlag |= SLIM_PANE_IFRAMEROOT;
						pane->fNextFlag |= SLIM_PANE_IFRAMEROOT;
						break;
					}
				}
			} else {
				if (!(pane->fPaneFlag & SLIM_PANE_IFRAMEROOT)) {
					break;
				} else {
					/* try iframe -> frame */
					if (TBrowserPane_AWSChangeChildPaneType(self, pane, slim_false /* split pane */)) {
						pane->fPaneFlag &= ~SLIM_PANE_IFRAMEROOT;
						pane->fNextFlag &= ~SLIM_PANE_IFRAMEROOT;
						break;
					}
				}
			}
		}
		pane = pane->fNextSibling;
	}
	return pane;
}

slim_int
TBrowserPane_NewSplitPane(TBrowserPane *self, slim_bool in_no_splitter, TBrowserPane **out_pane)
{
	TBrowserPane *pane;
	TAWSSplitter aws_splitter = slim_nil;
	TAWSPane aws_pane;
	slim_bool ok;

	*out_pane = slim_nil;
	if (!TBrowserPane_CanAllocNewPane(self, 1)) {
		TBrowser_PostError(TBrowserPane_Browser(self), SLIM_BROWSER_ERROR_TYPE_PANE,
			self, SLIM_BROWSER_ERROR_TOOMANY_PANES, slim_nil, 1);
		return SLIM_E_GENERIC;
	}
	if (in_no_splitter) {
		ok = TBrowserPane_AWSNewSplitPane(self, slim_nil, &aws_pane);
	} else {
		ok = TBrowserPane_AWSNewSplitPane(self, &aws_splitter, &aws_pane);
	}
	if (!ok) {
		TBrowser_PostError(TBrowserPane_Browser(self), SLIM_BROWSER_ERROR_TYPE_APP,
			slim_nil, SLIM_BROWSER_ERROR_NOMEMORY_AWS, slim_nil, SLIM_BROWSER_ERROR_AWS_SPLITPANE);
		return SLIM_E_GENERIC;
	}
	*out_pane = BrowserPane_New(self->fClass, self->fBrowserWindow, self, aws_pane);
	if (*out_pane == slim_nil) {
		/* delete unbound TAWSPane */
		(*self->fBrowserWindow->fAWSInterface->fDeleteSplitPaneProc)(aws_splitter, aws_pane);
		return SLIM_E_NOMEM;
	}
	(*out_pane)->fPaneFlag |= SLIM_PANE_NEWFRAME;
	if (aws_splitter != slim_nil) {
		(*out_pane)->fPaneFlag |= SLIM_PANE_HAS_OWN_SPLITTER;
		(*out_pane)->fNextFlag |= SLIM_PANE_HAS_OWN_SPLITTER;
		(*out_pane)->fAWSSplitter = aws_splitter;
	}

	if (!self->fFirstChild) {
		self->fFirstChild = *out_pane;
	} else {
		for(pane = self->fFirstChild; pane->fNextSibling; pane = pane->fNextSibling)
			/* empty loop */;
		pane->fNextSibling = *out_pane;
	}
	return SLIM_E_OK;
}

slim_int
TBrowserPane_ApplyFrameSetSchema(TBrowserPane *self, slim_pix in_page_frameset_pix)
{
	TBrowserWindow *window;
	TPageDepot *depot;
	TBrowserPane *frameset_pane;
	TBrowserPane **pane;
	TAWSSplitter *aws_splitter;
	TAWSPane *aws_pane;
	TPageFrameSet *page_frameset;
	TPageFrameBase *page_frame;
	TFrameSetSchema *schema;
	slim_int err, num, i;
	slim_pix pix;
	slim_bool ok;

	window = TBrowserPane_BrowserWindow(self);
	depot = TBrowserPane_PageDepot(self);
	page_frameset = TPageDepot_LocateItem(depot, in_page_frameset_pix);
	num = page_frameset->fInfo.fRows * page_frameset->fInfo.fCols;
	frameset_pane = page_frameset->fBrowserPane;
	TPageDepot_UnlocateItem(depot, in_page_frameset_pix);
	if (frameset_pane == slim_nil)
		return SLIM_E_OK;

	pane = slim_memory_zeroalloc(sizeof(TBrowserPane *) * num);
	if (pane == slim_nil)
		return SLIM_E_NOMEM;
	aws_splitter = slim_memory_zeroalloc(sizeof(TAWSSplitter) * num);
	if (aws_splitter == slim_nil) {
		slim_memory_free(pane);
		return SLIM_E_NOMEM;
	}
	aws_pane = slim_memory_zeroalloc(sizeof(TAWSPane) * num);
	if (aws_pane == slim_nil) {
		slim_memory_free(aws_splitter);
		slim_memory_free(pane);
		return SLIM_E_NOMEM;
	}

	ok = slim_true;
	pix = TPageDepot_FirstChild(depot, in_page_frameset_pix);
	for (i = 0; i < num && pix != slim_pix_nil; pix = TPageDepot_NextItem(depot, pix)) {
		page_frame = TPageDepot_LocateItem(depot, pix);
		if (!(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME)) {
			pane[i] = page_frame->fBrowserPane;
			if (pane[i] != slim_nil) {
				aws_pane[i] = pane[i]->fAWSPane;
				if (pane[i]->fPaneFlag & SLIM_PANE_HAS_OWN_SPLITTER) {
					aws_splitter[i] = pane[i]->fAWSSplitter;
				} else {
					aws_splitter[i] = slim_nil;
				}
			} else {
				aws_pane[i] = slim_nil;
				aws_splitter[i] = slim_nil;
			}
			if (aws_pane[i] == slim_nil)
				ok = slim_false;
			i++;
		}
		TPageDepot_UnlocateItem(depot, pix);
		if (!ok) {
			slim_memory_free(aws_pane);
			slim_memory_free(aws_splitter);
			slim_memory_free(pane);
			/* It has been already failed on TBrowserPane_NewSplitPane() */
			return SLIM_E_OK;	
		}
	}

	/* child frames are less than cols * rows; allocate dummy panes */
	for (; i < num; i++) {
#ifdef SLIM_CONFIG_USE_PLATE
		err = TBrowserPane_NewSplitPane(self, slim_false, &pane[i]);
#else
		err = TBrowserPane_NewSplitPane(self, slim_true /* TAWSSplitter is not needed */, &pane[i]);
#endif
		if (err != SLIM_E_OK) {
			slim_memory_free(aws_pane);
			slim_memory_free(aws_splitter);
			slim_memory_free(pane);
			return err;
		}
		pane[i]->fPaneFlag |= SLIM_PANE_DUMMYPANE;
		pane[i]->fNextFlag |= SLIM_PANE_DUMMYPANE;

		aws_pane[i] = pane[i]->fAWSPane;
		aws_splitter[i] = slim_nil;
	}

	page_frameset = TPageDepot_LockItem(depot, in_page_frameset_pix);
	schema = TFrameSetInfo_MakeFrameSetSchema(&page_frameset->fInfo);
	TPageDepot_UnlockItem(depot, in_page_frameset_pix);
	if (!schema) {
		slim_memory_free(aws_pane);
		slim_memory_free(aws_splitter);
		slim_memory_free(pane);
		return SLIM_E_NOMEM;
	}

	ok = TBrowserPane_AWSApplyFrameSetSchema(frameset_pane, schema, aws_splitter, aws_pane);
	slim_memory_free(schema);
	slim_memory_free(aws_splitter);
	slim_memory_free(aws_pane);
	if (!ok) {
		TBrowser_PostError(window->fApp, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil,
			SLIM_BROWSER_ERROR_NOMEMORY_AWS, slim_nil, SLIM_BROWSER_ERROR_AWS_SPLITPANE);
		slim_memory_free(pane);
		return SLIM_E_GENERIC;
	}

	frameset_pane->fPaneFlag |= SLIM_PANE_FRAMESETSCHEMA_APPLIED;

	for (i = 0; i < num; i++) {
		SLIM_ASSERT(pane[i] != slim_nil);
		pane[i]->fPaneFlag &= ~SLIM_PANE_WAITING_REUSE;
		pane[i]->fPaneFlag |= SLIM_PANE_FRAMESCHEMA_APPLIED;
		if (i > 0)
			TBrowserPane_ChainChildAfter(frameset_pane, pane[i-1], pane[i]);
		else
			TBrowserPane_ChainChildAfter(frameset_pane, slim_nil, pane[i]);
	}
	slim_memory_free(pane);

	if (window->fFocusedPane == frameset_pane) {
		window->fFocusedPane = frameset_pane->fFirstChild;
	} else if (window->fFocusedPane == slim_nil) {
		if (window->fSelectedPane == slim_nil ||
			TBrowserPane_IsDescendantPane(frameset_pane, window->fSelectedPane)) {
			window->fFocusedPane = frameset_pane->fFirstChild;
		}
	}
	if (window->fTextSelectionPane == frameset_pane || window->fTextSelectionPane == slim_nil)
		window->fTextSelectionPane = frameset_pane->fFirstChild;

	return SLIM_E_OK;
}

void
TBrowserPane_CancelFrameSetSchema(TBrowserPane *self)
{
	TBrowserPane *pane;

	SLIM_ASSERT(TBrowserPane_IsFrameSet(self));
	TBrowserPane_AWSCancelFrameSetSchema(self);
	self->fPaneFlag &= ~SLIM_PANE_FRAMESETSCHEMA_APPLIED;

	pane = self->fFirstChild;
	while (pane != slim_nil) {
		pane->fPaneFlag &= ~SLIM_PANE_FRAMESCHEMA_APPLIED;
		pane = pane->fNextSibling;
	}
}

void
TBrowserPane_CleanUpFrameSet(TBrowserPane *self)
{
	TBrowserPane *pane, *prev, *next;
	TPageDepot *depot;
	TPageFrameBase *page_frame;

	SLIM_ASSERT(TBrowserPane_IsFrameSet(self));
	depot = TBrowserPane_PageDepot(self);
	pane = self->fFirstChild;
	prev = slim_nil;
	while (pane != slim_nil) {
		next = pane->fNextSibling;
		if (!(pane->fPaneFlag & SLIM_PANE_FRAMESCHEMA_APPLIED)) {
			if (pane->fPageFramePix != slim_pix_nil) {
				page_frame = TPageDepot_LocateItem(depot, pane->fPageFramePix);
				page_frame->fBrowserPane = slim_nil;
				TPageDepot_UnlocateItem(depot, pane->fPageFramePix);
				pane->fPageFramePix = pane->fFramePix = slim_pix_nil;
			}
			if ((pane->fPaneFlag & (SLIM_PANE_NEWFRAME|SLIM_PANE_WAITING_REUSE)) == SLIM_PANE_NEWFRAME) {
				SLIM_ASSERT(pane->fFirstChild == slim_nil);
				if (prev == slim_nil)
					self->fFirstChild = next;
				else
					prev->fNextSibling = next;
				TBrowserPane_TidyOne(pane, SLIM_PANE_TIDY_DELETE);
				TBrowserPane_Delete(pane);
			} else {
				prev = pane;
			}
		} else {
			prev = pane;
		}
		pane = next;
	}
}

TBrowserPane *
TBrowserPane_NewIFrame(TBrowserPane *self, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane)
{
	TBrowserPane *new_pane, *last_pane;

	new_pane = BrowserPane_New(self->fClass, self->fBrowserWindow, self, in_aws_pane);
	if (new_pane == slim_nil){
		/* (*awsif->fDeleteInsidePaneProc)(in_aws_splitter, in_aws_pane); */
		return slim_nil;
	}
	TBrowserPane_SetMarginAndScrolling(new_pane, -1, -1, SLIM_LAYOUT_SCROLLING_AUTO);
	self->fPaneFlag |= SLIM_PANE_IFRAME_PARENT;
	if(!self->fFirstChild){
		self->fFirstChild = new_pane;
	}else{
		for(last_pane = self->fFirstChild; last_pane->fNextSibling; last_pane = last_pane->fNextSibling)
			/* empty loop */;
		last_pane->fNextSibling = new_pane;
	}
	new_pane->fAWSSplitter = in_aws_splitter;
	new_pane->fPaneFlag |= (SLIM_PANE_IFRAMEROOT|SLIM_PANE_HAS_OWN_SPLITTER|SLIM_PANE_NEWFRAME);
	new_pane->fNextFlag |= (SLIM_PANE_IFRAMEROOT|SLIM_PANE_HAS_OWN_SPLITTER);
	return new_pane;
}

void
TBrowserPane_SetTitle(TBrowserPane *self, TString in_title, slim_int in_charset)
{
	TString title;

	if (self->fPaneFlag & SLIM_PANE_PSEUDO_PLACEHOLDER)
		return;
	if (in_title)
		title = String_NewTS(in_title);
	else
		title = String_NewSS(slim_nil, 0);
	if (title == slim_nil)
		return;
	if (self->fTitle)
		TString_Delete(self->fTitle);
	TBrowserPane_AWSSetPaneTitle(self, title, in_charset);
	if (in_title) {
		self->fTitle = title;
	} else {
		self->fTitle = slim_nil;
		TString_Delete(title);
	}
}

/* TBrowserPaneTraverse */

void
TBrowserPaneTraverse_Initialize(TBrowserPaneTraverse *self, TBrowserPane *in_pane, slim_int in_dir)
{
	self->fPane = in_pane;
	self->fDirection = (slim_short)in_dir;	SLIM_ASSERT_TYPE(self->fDirection, slim_short);
	self->fVisited = 0;
}

slim_bool
TBrowserPaneTraverse_Visited(TBrowserPaneTraverse *self, TBrowserPane *in_pane, slim_int in_dir)
{
	if (!self->fVisited)
		return slim_false;
	else
		return in_pane == self->fPane && in_dir == self->fDirection;
}

slim_int
TBrowserPaneTraverse_NextX(TBrowserPaneTraverse *self, TBrowserPane **out_pane, slim_int *out_dir,
						   slim_bool in_skip_invalidated_pane)
{
	TBrowserPane *pane, *parent;
	slim_int depth;

	depth = 0;
	if (!self->fVisited){
		self->fVisited = 1;
		*out_pane = self->fPane;
		*out_dir = self->fDirection;
		return depth;
	}
	pane = self->fPane;
	if (self->fDirection == SLIM_DOWN){
		pane = pane->fFirstChild;
		if (in_skip_invalidated_pane) {
			while (pane != slim_nil && (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				pane = pane->fNextSibling;
			}
		}
		if (pane) {
			depth = 1;
		} else {
			pane = self->fPane;
			self->fDirection = SLIM_UP;
		}
	} else {
		SLIM_ASSERT(!in_skip_invalidated_pane || !(pane->fPaneFlag & SLIM_PANE_WAITING_REUSE));
		parent = pane->fParent;
		pane = pane->fNextSibling;
		if (in_skip_invalidated_pane) {
			while (pane != slim_nil && (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
				pane = pane->fNextSibling;
			}
		}
		if (pane) {
			self->fDirection = SLIM_DOWN;
		} else {
			pane = parent;
			depth = -1;
		}
	}
	self->fPane = pane;
	*out_pane = self->fPane;
	*out_dir = self->fDirection;
	return depth;
}

void
TBrowserPaneTraverse_LastVisited(TBrowserPaneTraverse *self, TBrowserPane **out_pane, slim_int *out_dir)
{
	if (!self->fVisited && self->fDirection == SLIM_DOWN){
		*out_pane = slim_nil;
	}else{
		*out_pane = self->fPane;
		*out_dir = self->fDirection;
	}
}

void
TBrowserPaneTraverse_SkipDescendants(TBrowserPaneTraverse *self)
{
	SLIM_ASSERT(self->fDirection == SLIM_DOWN && self->fVisited);
	self->fDirection = SLIM_UP;
	self->fVisited = 0;
}

slim_int
TBrowserPane_CharSetX(TBrowserPane *self, slim_int in_which)
{
	TNetDoc *netdoc;
	TContentParser *parser;
	TPageOutline *outline;
	netdoc = TBrowserPane_NetDoc(self);
	if(!netdoc)
		return SLIM_CHARSET_UNKNOWN;
	outline = TBrowserPane_PageOutline(self);
	if (outline && (outline->fFlag & SLIM_OUTLINE_DOCTREEREADY)){
		switch(in_which){
		case SLIM_PANE_CHARSET_ORIGINAL:
			return TPageOutline_OriginalCharSet(outline);
		case SLIM_PANE_CHARSET_INTERNAL:
			return TPageOutline_ContentStringCharSet(outline);
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_CHARSET_UNKNOWN;
		}
	}

	parser = (TContentParser *)&netdoc->fContentParserStore;
	if(parser->fClass){
		switch(in_which){
		case SLIM_PANE_CHARSET_ORIGINAL:
			return TI18NConverter_DeterminedCharSet(&parser->fI18NConverter);
		case SLIM_PANE_CHARSET_INTERNAL:
			return TI18NConverter_ConvertedCharSet(&parser->fI18NConverter);
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_CHARSET_UNKNOWN;
		}
	}
	return SLIM_CHARSET_UNKNOWN;
}

static void
TBrowserPane_RenovateOne(TBrowserPane *self, TRenovateInfo *in_info)
{
	slim_int abort_flag;

	self->fPaneFlag |= SLIM_PANE_CONTENT_BY_RENOVATING;

	if (TBrowserPane_IsStarted(self) && !(self->fPaneFlag & SLIM_PANE_FRAMESET_NEST)) {
		switch (in_info->fReason) {
		case SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
			if (self->fBrowsingMode == SLIM_BROWSER_RAPID_BROWSING_MODE
			    && self->fRapidRenderingState == SLIM_PANE_RRSTATE_WAIT_RENOVATE) {
				self->fBrowsingMode = self->fNextBrowsingMode;
				self->fRapidRenderingState = SLIM_PANE_RRSTATE_DORMANT;
			}
#endif
			break;
		case SLIM_BROWSER_RENOVATE_I18NPARAM_CHANGED:
			self->fPaneFlag |= SLIM_PANE_WAITING_CHANGE_I18NPARAM;
			/* fall through */
		default:
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
			{
				slim_int rr_state, next_browsing_mode;

				rr_state = self->fRapidRenderingState;
				next_browsing_mode = self->fNextBrowsingMode;
				abort_flag = TBrowserPane_SetPagePref(self);
				TBrowserPane_AbortOne(self, SLIM_PANE_ABORT_PAGEMAKE|SLIM_PANE_ABORT_DEPOT, slim_true);
				TPageDepot_AbortInclusion(&self->fPageDepot, abort_flag);
				self->fNextBrowsingMode = next_browsing_mode;
				self->fRapidRenderingState = rr_state;
			}
#else
			abort_flag = TBrowserPane_SetPagePref(self);
			TBrowserPane_AbortOne(self, SLIM_PANE_ABORT_PAGEMAKE|SLIM_PANE_ABORT_DEPOT, slim_true);
			TPageDepot_AbortInclusion(&self->fPageDepot, abort_flag);
#endif
			break;
		}
	}
}

void
TBrowserPane_Renovate(TBrowserPane *self, TRenovateInfo *in_info)
{
	TBrowserPane *pane, *root;
	TBrowserPaneTraverse trav;
	TI18NConvParam i18n_conv_param;
	slim_int dir;
	TPageFrameBase *page_frame;
	TBrowserPane *parent;

	if (self->fPaneFlag & (SLIM_PANE_UNLOAD_FIRED|SLIM_PANE_UNLOAD_DONE)) {
		return;
	}

	root = self;
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	if (in_info->fReason == SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE &&
		(self->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE)) {
		/* renovate to upgrade browsing mode */
		/* search "renovate-root" panes to avoid needless renovating */
		root = slim_nil;
	}
#endif
	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);

		if (!(pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
			if (dir == SLIM_DOWN) {
#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
				if (in_info->fReason == SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE
					&& root == slim_nil
					&& pane->fBrowsingMode == SLIM_BROWSER_RAPID_BROWSING_MODE
					&& pane->fRapidRenderingState == SLIM_PANE_RRSTATE_WAIT_RENOVATE)
					root = pane;
#endif
			} else {
				if (root)
					TBrowserPane_RenovateOne(pane, in_info);
				if (pane == root) {
					slim_pix frame, pageframe;
					frame = pane->fFramePix;
					pageframe = pane->fPageFramePix;
					root = slim_nil;
					TBrowserPane_Tidy(pane, SLIM_PANE_TIDY_RENOVATE);
					parent = TBrowserPane_GetParentIgnoreFrameSet(self);
					if (pageframe != slim_pix_nil && parent != slim_nil) {
						page_frame = TPageDepot_LocateItem(&(parent->fPageDepot), pageframe);
						page_frame->fBrowserPane = pane;
						TPageDepot_UnlocateItem(&(parent->fPageDepot), pageframe);
 					}
					pane->fFramePix = frame;
					pane->fPageFramePix = pageframe;
					if (in_info->fReason == SLIM_BROWSER_RENOVATE_I18NPARAM_CHANGED) {
						i18n_conv_param.fRequestedCharSet = in_info->fRequestCharset;
						i18n_conv_param.fAutoDetectLangSet = in_info->fAutoDetectLangset;
						TBrowserPane_Restart(pane, &i18n_conv_param, slim_false /* renovate */);
					} else {
						TBrowserPane_Restart(pane, slim_nil, slim_false /* renovate */);
					}
				}
			}
		}
	}
}

slim_bool
TBrowserPane_OpenBlankPage(TBrowserPane *self, TURLString in_url, slim_int in_flag)
{
	TURLString empty_url;
	slim_bool ok;

	if(!in_url){
		empty_url = URLString_NewSS(SLIM_T("about:blank"), 11);
		if(!empty_url)
			return slim_false;
	}else{
		empty_url = slim_nil;
	}

	ok = TBrowserPane_OpenDocumentWriteWithLength(self, in_url ? in_url : empty_url, SLIM_MIME_TEXT_HTML, SLIM_T("<html></html>"), 13, SLIM_CHARSET_US_ASCII, in_flag);
	if(ok){
		TContent_CloseDocumentWrite(self->fNextContent);
	}

	if(empty_url)
		TURLString_Delete(empty_url);
	return ok;
}

slim_bool
TBrowserPane_OpenDocumentWriteWithLength(TBrowserPane *self, TURLString in_pretended_url, slim_int in_content_type,
		slim_char *in_s, slim_int in_text_len, slim_int in_charset, slim_int in_flag)
{
	slim_int err;
	TContent content;
	slim_bool ok;

	TBrowserPane_AbortOne(self, SLIM_PANE_ABORT_CONTENT, slim_false);

	err = Content_OpenDocumentWrite(self->fClass->fContentClass, in_pretended_url, in_content_type,
		in_charset, in_flag, &content);
	if (err != SLIM_E_OK)
		return slim_false;

	if (in_s) {
		ok = TContent_DocumentWrite(content, in_s, in_text_len);
	} else {
		ok = slim_true;
	}
	if (ok) {
		TBrowserPane_OpenNextContent(self, content);
	} else {
		TContent_Close(content);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TBrowserPane_OpenDocumentWrite(TBrowserPane *self, TURLString in_pretended_url, slim_int in_content_type,
		TString in_init_text, slim_int in_charset, slim_int in_flag)
{
	slim_int len;
	slim_char *s;
	slim_bool ret;

	if (in_init_text != slim_nil) {
		s = TString_Lock(in_init_text);
		len = slim_strlen(s);
	} else {
		s = slim_nil;
		len = 0;
	}
	ret = TBrowserPane_OpenDocumentWriteWithLength(self, in_pretended_url, in_content_type, s, len, in_charset, in_flag);
	if (in_init_text != slim_nil) {
		TString_Unlock(in_init_text);
	}
	return ret;
}

slim_int
TBrowserPane_MagToExternal(TBrowserPane *self, slim_int in_n)
{
	if (in_n == 0)
		return 0;
	in_n = slim_www_adjust_coord2(in_n, TBrowserPane_MagNumer(self), TBrowserPane_MagDenom(self));
	if (in_n == 0)
		return 1;
	return in_n;
}

slim_int
TBrowserPane_MagToInternal(TBrowserPane *self, slim_int in_n)
{
	if (in_n == 0)
		return 0;
	in_n = slim_www_adjust_coord2(in_n, TBrowserPane_MagDenom(self), TBrowserPane_MagNumer(self));
	if (in_n == 0)
		return 1;
	return in_n;
}

slim_int
TBrowserPane_TextMagToExternal(TBrowserPane *self, slim_int in_n)
{
	if (in_n == 0)
		return 0;
	in_n = slim_www_adjust_coord2(in_n, TBrowserPane_TextMagNumer(self), TBrowserPane_TextMagDenom(self));
	if (in_n == 0)
		return 1;
	return in_n;
}

slim_int
TBrowserPane_TextMagToInternal(TBrowserPane *self, slim_int in_n)
{
	if (in_n == 0)
		return 0;
	in_n = slim_www_adjust_coord2(in_n, TBrowserPane_TextMagDenom(self), TBrowserPane_TextMagNumer(self));
	if (in_n == 0)
		return 1;
	return in_n;
}

static void
TBrowserPane_AbortScriptOne(TBrowserPane *self)
{
	TNetDoc *netdoc;

	netdoc = TBrowserPane_NetDoc(self);
	if (netdoc)
		TNetDoc_TidyScript(netdoc);
	TPageDepot_AbortScriptList(TBrowserPane_PageDepot(self));
	TPageDepot_AbortScriptEngine(TBrowserPane_PageDepot(self));
}

SLIM_API void
TBrowserPane_AbortScriptX(TBrowserPane *self, slim_bool in_stop)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane;
	slim_int dir;

	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			TBrowserPane_AbortScriptOne(pane);
			if (in_stop) {
				pane->fPaneFlag |= SLIM_PANE_SCRIPT_STOPPED;

				/* against META REFRESH and JavaScript Alert dialog attack */
				/* Ugh!: another API is desirable */
				pane->fPageDepot.fFlag |= SLIM_DEPOT_INHIBIT_CLIENTPULL;

				TBrowser_ZapJSRelatedCommands(pane->fBrowserWindow->fApp, pane);
			}
		}
	}
}

void
TBrowserPane_LoadImageOnDemand(TBrowserPane *self, slim_pix in_incl_pix)
{
	TRect bound;
	slim_int margin;

	margin = TBrowserWindow_AutoLoadImageBound(TBrowserPane_BrowserWindow(self));
	if (margin >= 0) {
		if (!TPageLayout_BoundRectWithMargin(&self->fPageLayout, margin, &bound))
			return;
		if (in_incl_pix)
			TPageDepot_LoadInsideImage(&self->fPageDepot, in_incl_pix, &bound);
		else
			TPageDepot_LoadAllImageInsideRegion(&self->fPageDepot, &bound);
	}
}

void
TBrowserPane_DeleteDispensableImage(TBrowserPane *self, slim_pix in_incl_pix, slim_bool in_force)
{
	TRect bound;
	slim_int margin;

	if (!TPageDepot_CheckFlag(&self->fPageDepot, SLIM_DEPOT_STARTED))
		return;

	if (in_force) {
		if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(self->fBrowserWindow))
			margin = SLIM_INT_MAX;
		else
			margin = 0;
	} else {
		margin = TBrowserWindow_DeleteImageBound(TBrowserPane_BrowserWindow(self));
	}
	if (margin >= 0) {
		if (!TPageLayout_BoundRectWithMargin(&self->fPageLayout, margin, &bound)) {
			if (in_incl_pix)
				TPageDepot_DeleteOutsidePixmap(&self->fPageDepot, in_incl_pix, slim_nil, slim_false);
			else
				TPageDepot_DelAllPixmapOutsideRegion(&self->fPageDepot, slim_nil);
			return;
		}
		if (in_incl_pix)
			TPageDepot_DeleteOutsidePixmap(&self->fPageDepot, in_incl_pix, &bound, slim_false);
		else
			TPageDepot_DelAllPixmapOutsideRegion(&self->fPageDepot, &bound);
	} else if (margin == SLIM_INT_MIN) {
		if (in_incl_pix)
			TPageDepot_DeleteOutsidePixmap(&self->fPageDepot, in_incl_pix, slim_nil, slim_false);
		else
			TPageDepot_DelAllPixmapOutsideRegion(&self->fPageDepot, slim_nil);
	}
}

void
TBrowserPane_ResetAnimation(TBrowserPane *self)
{
	TRect r;

	if (!TPageDepot_CheckFlag(&self->fPageDepot, SLIM_DEPOT_STARTED))
		return;

	TPageDepot_DelAllPixmapOutsideRegionX(&self->fPageDepot, slim_nil, slim_true);
	TPageLayout_ContentRect(&self->fPageLayout, &r);
	TBrowserPane_AWSInvalRect(self, &r);
	TBrowserPane_AWSUpdatePane(self);
}

slim_bool
TBrowserPane_ElementAttrValToString(TBrowserPane *self, slim_pix in_pix,
	slim_char *in_name, slim_int in_len, slim_int in_case, TString *out_value)
{
	TOutlineItem *item;
	slim_bool found;
	slim_char *str;
	slim_int charset;
	TPageOutline *outline;
	slim_offlen val;

	SLIM_OFFLEN_UNINITIALIZE(val);

	*out_value = slim_nil;

	outline = TBrowserPane_PageOutline(self);
	if(!outline)
		return slim_false;
	item = TPageOutline_LocateItem(outline, in_pix);
	found = slim_false;
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
			|| item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT) {
		found = TPageOutline_FindAttributeBySS(outline, item->uSimpleElement.fAttrPix, in_name, in_len, SLIM_xxML_ANON, &val.off, &val.len);
	}
	TPageOutline_UnlocateItem(outline, in_pix);
	if(!found)
		return slim_false;

	if(val.off < 0){
		/* has no equal */
		*out_value = slim_nil;
		return slim_true;
	}
		
	charset = TPageOutline_ContentStringCharSet(outline);
	str = TPageOutline_LockContentString(outline, val.off);
	*out_value = slim_www_make_html_cdata_string(str, val.len, self, charset, charset, in_case);
	TPageOutline_UnlockContentString(outline);
	return slim_true;
}


struct ElemContToStrArg {
	TString fString;
	TStringFormatCookie fFormat;
	slim_char *fContStr;
	slim_bool fOK;
};

static slim_int
PageOutlineForeach_ElemContToString(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct ElemContToStrArg *arg = (struct ElemContToStrArg *)in_arg;
	TOutlineItem *item = (TOutlineItem *)in_item;
	
	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT) {
		arg->fOK = TString_FormatSS(arg->fString, &arg->fFormat, arg->fContStr + item->uText.fOffset, item->uText.fLength);
		if(!arg->fOK)
			return SLIM_FOREACH_E_BREAK;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

slim_bool
TBrowserPane_ElementContentToString(TBrowserPane *self, slim_pix in_pix, TString *out_content)
{
	TPageOutline *outline;
	struct ElemContToStrArg arg;

	*out_content = slim_nil;
	outline = TBrowserPane_PageOutline(self);
	if(!outline)
		return slim_false;
	arg.fString = String_NewSS(slim_nil, 0);
	if (arg.fString == slim_nil)
		return slim_false;

	TString_ContinueFormat(arg.fString, &arg.fFormat, 0);
	arg.fContStr = TPageOutline_LockContentString(outline, 0);
	arg.fOK = slim_true;

	TPageOutline_Foreach1(outline, in_pix, PageOutlineForeach_ElemContToString, (slim_opaque)&arg, slim_nil);
	TPageOutline_UnlockContentString(outline);
	TString_EndFormat(arg.fString, &arg.fFormat);
	if(!arg.fOK){
		TString_Delete(arg.fString);
		return slim_false;
	}
	*out_content = arg.fString;
	return slim_true;
}

struct ForeachGetElementByIDArg {
	TPageOutline *fOutline;
	slim_split_ss fID;
	slim_char *fContStr;
	TOutlineNameID fNameID; /* read only */
};

static slim_int
PageOutlineForeach_GetElementByID(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct ForeachGetElementByIDArg *arg = (struct ForeachGetElementByIDArg *)in_arg;
	TOutlineItem *item = (TOutlineItem *)in_item;
	slim_offlen val;

	SLIM_OFFLEN_UNINITIALIZE(val);

	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
			|| item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT){
	    if(TPageOutline_FindAttributeBySS(arg->fOutline, item->uSimpleElement.fAttrPix,
		SLIM_T("id"), 2, SLIM_xxML_ANON, &val.off, &val.len)
	       && slim_ss_streq_ss(arg->fContStr+val.off, val.len, arg->fID.s, arg->fID.len)
		    ) {
		    arg->fNameID = item->uSimpleElement.fNameID;
		    return SLIM_FOREACH_E_BREAK;
	    }
	}
	return SLIM_FOREACH_E_CONTINUE;
}

slim_pix
TBrowserPane_GetElementByID(TBrowserPane *self, slim_char *in_id, slim_int in_len, TString *out_elem_name)
{
	TPageOutline *outline;
	slim_pix pix, root;
	struct ForeachGetElementByIDArg arg;

	outline = TBrowserPane_PageOutline(self);
	if(!outline)
		return slim_pix_nil;
	SLIM_SPLIT_SS_SET(arg.fID, in_id, in_len);
	arg.fOutline = outline;
	arg.fContStr = TPageOutline_LockContentString(outline, 0);
	root = TPageOutline_Root(outline);
	if(!TPageOutline_Foreach1(outline, root, PageOutlineForeach_GetElementByID, (slim_opaque)&arg, &pix))
		pix = slim_pix_nil;
	TPageOutline_UnlockContentString(outline);
	if(out_elem_name && pix){
		slim_split_ss name;
		if (TOutlineNameID_Lock(&arg.fNameID, slim_true, &name)) {
			*out_elem_name = String_NewSS(name.s, name.len);
			TOutlineNameID_Unlock(&arg.fNameID, slim_true);
		} else {
			pix = slim_pix_nil;
		}
	}
	return pix;
}


struct ForeachGetElementsByTagNameArg {
	TOutlineNodeList *fList;
	slim_split_ss fName;
};

static slim_int
PageOutlineForeach_GetElementsByTagName(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	struct ForeachGetElementsByTagNameArg *arg = (struct ForeachGetElementsByTagNameArg *)in_arg;
	TOutlineItem *item = (TOutlineItem *)in_item;

	if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT
	    || item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT){
		if(TOutlineNameID_MatchBySS(&item->uSimpleElement.fNameID, arg->fName.s, arg->fName.len, SLIM_xxML_ANON, slim_true)){
			if(!TOutlineNodeList_Append(arg->fList, in_pix))
				return SLIM_FOREACH_E_BREAK;
		}
	}
	return SLIM_FOREACH_E_CONTINUE;
}

TOutlineNodeList *
TBrowserPane_GetElementsByTagName(TBrowserPane *self, slim_char *in_name, slim_int in_len)
{
	struct ForeachGetElementsByTagNameArg arg;
	TPageOutline *outline;

	outline = TBrowserPane_PageOutline(self);
	if(!outline)
		return slim_nil;
	arg.fList = OutlineNodeList_New(outline);
	if(!arg.fList)
		return slim_nil;

	SLIM_SPLIT_SS_SET(arg.fName, in_name, in_len);

	if(TPageOutline_Foreach1(outline, TPageOutline_Root(outline), PageOutlineForeach_GetElementsByTagName, (slim_opaque)&arg, slim_nil)){
		TOutlineNodeList_Delete(arg.fList);
		return slim_nil;
	}
	return arg.fList;
}

SLIM_API slim_pix
TBrowserPane_FocusedTarget(TBrowserPane *self)
{
	if (!TBrowserPane_IsStarted(self))
		return slim_pix_nil;
	return self->fFocusedEventTarget;
}

SLIM_API slim_int
TBrowserPane_CurrentDocTypeMode(TBrowserPane *self)
{
	TPageOutline *outline;

	if (TBrowserPane_IsStarted(self)) {
		outline = TBrowserPane_PageOutline(self);
		if (outline != slim_nil) {
			if (outline->fFlag & SLIM_OUTLINE_HTMLQUIRKSMODE)
				return SLIM_PREF_DOCTYPEMODE_QUIRKS;
			if (outline->fFlag & SLIM_OUTLINE_FULLSTANDARDSMODE)
				return SLIM_PREF_DOCTYPEMODE_FULL_STANDARDS;
		}
	}
	return SLIM_PREF_DOCTYPEMODE_ALMOST_STANDARDS;
}

SLIM_API slim_int
TBrowserPane_MakeStyleGroupList(TBrowserPane *self, slim_int in_flag, TPageStyleGroupList *out_list)
{
	TPageDepot *depot;
	TPageStyle *page_style;
	slim_int i, n = 0;
	slim_pix pix;
	slim_bool add;

	out_list->fPane = self;
	out_list->fGroups = 0;
	out_list->fList = slim_nil;
	depot = TBrowserPane_PageDepot(self);
	if ((depot->fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_WAIT_RESTART)) != SLIM_DEPOT_STARTED)
		return 0;

	pix = TPageDepot_FirstChild(depot, depot->fPageStyleTree);
	while (pix != slim_pix_nil) {
		n++;
		pix = TPageDepot_NextItem(depot, pix);
	}
	out_list->fList = slim_memory_zeroalloc(sizeof(TFixedString) * n /* Ugh!: */);
	if (out_list->fList == slim_nil)
		return SLIM_E_NOMEM;

	pix = TPageDepot_FirstChild(depot, depot->fPageStyleTree);
	while (pix != slim_pix_nil) {
		page_style = TPageDepot_LockItem(depot, pix);
		if (page_style->fTitle == slim_nil) {
			add = slim_false;
		} else {
			add = slim_true;
			for (i = 0; i < out_list->fGroups; i++) {
				if (TFixedString_EqualFS(out_list->fList[i], page_style->fTitle)) {
					add = slim_false;
					break;
				}
			}
		}
		if (add) {
			out_list->fList[out_list->fGroups] = FixedString_NewFS(page_style->fTitle);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (out_list->fList[out_list->fGroups] == slim_nil) {
				TPageDepot_UnlockItem(depot, pix);
				TPageStyleGroupList_Tidy(out_list);
				return SLIM_E_NOMEM;
			}
#endif
			out_list->fGroups++;
		}
		TPageDepot_UnlockItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	return out_list->fGroups;
}

SLIM_API TFixedString
TPageStyleGroupList_Title(TPageStyleGroupList *self, slim_int in_index, slim_int *out_charset)
{
	if (out_charset)
		*out_charset = TBrowserPane_InternalCharSet(self->fPane);
	if (self->fList == slim_nil || in_index < 0 || self->fGroups <= in_index)
		return slim_nil;
	return self->fList[in_index];
}

SLIM_API void
TPageStyleGroupList_Tidy(TPageStyleGroupList *self)
{
	slim_int i, n;

	n = self->fGroups;
	self->fGroups = 0;
	if (self->fList == slim_nil)
		return;
	for (i = 0; i < n; i++) {
		if (self->fList[i] != slim_nil)
			TFixedString_Delete(self->fList[i]);
	}
	slim_memory_free(self->fList);
	self->fList = slim_nil;
}

SLIM_API void
TBrowserPane_DefaultStyleGroup(TBrowserPane *self, TFixedString *out_group_title, slim_int *out_charset)
{
	if (out_group_title)
		*out_group_title = self->fDefaultStyleGroup;
	if (out_charset)
		*out_charset = TBrowserPane_InternalCharSet(self);
}

SLIM_API slim_int
TBrowserPane_SelectedStyleGroup(TBrowserPane *self, TFixedString *out_group_title, slim_int *out_charset)
{
	if (out_group_title) {
		if (self->fSelectedStyleGroup != slim_nil)
			*out_group_title = self->fSelectedStyleGroup;
		else
			*out_group_title = self->fDefaultStyleGroup;
	}
	if (out_charset)
		*out_charset = TBrowserPane_InternalCharSet(self);
	return self->fStyleGroupFlag;
}

void
TBrowserPane_MarkIFrameDeselecting(TBrowserPane *self, slim_bool in_set)
{
	TPageDepot *depot;
	TPageFrame *page_frame;

	SLIM_ASSERT(self->fPaneFlag & SLIM_PANE_IFRAMEROOT);
	SLIM_ASSERT(TBrowserWindow_SelectedPane(self->fBrowserWindow) == self);
	if (self->fPageFramePix == slim_pix_nil)
		return;

	depot = &self->fParent->fPageDepot;
	if (depot->fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_WAIT_RESTART)) {
		page_frame = TPageDepot_LocateItem(depot, self->fPageFramePix);
		if (in_set)
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_DESELECTING;
		else
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_DESELECTING;
		TPageDepot_UnlocateItem(depot, self->fPageFramePix);
	}
}
void
TBrowserPane_CompleteDeselectIFrame(TBrowserPane *self, slim_pix in_fb_pix)
{
	TPageDepot *depot;
	TPageEditor *editor;
	TPageOutline *outline;
	TOutlineItem_Element *ol_elem;
	TPageFrameBase *page_frame;
	TDepotTree *tree;
	TDepotTreeTraverse trav;
	TEditorStyle_InlineEx *style_ex;
	TEditorItem_Inline *inline_item;
	slim_int dir, width, height;
	slim_pix pix, inline_pix;
	slim_bool complete;

	depot = TBrowserPane_PageDepot(self);
	editor = TBrowserPane_PageEditor(self);
	outline = TPageDepot_PageOutline(depot);
	tree = &depot->fTree;
	TDepotTreeTraverse_Initialize(&trav, depot->fPageFrameList, SLIM_DOWN);
	TDepotTreeTraverse_Next(&trav, tree, &pix, &dir); /* skip fPageFrameList */
	for (;;) {
		if (TDepotTreeTraverse_Visited(&trav, depot->fPageFrameList, SLIM_UP))
			break;
		TDepotTreeTraverse_Next(&trav, tree, &pix, &dir);
		if (dir == SLIM_DOWN) {
			page_frame = TPageDepot_LockItem(depot, pix);
			if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_DESELECTING) != SLIM_FLAG_NONE) {
				if ((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_IFRAME) != SLIM_FLAG_NONE &&
					page_frame->fBrowserPane != slim_nil && page_frame->fOutlinePix != slim_pix_nil) {
					ol_elem = TPageOutline_LocateItem(outline, page_frame->fOutlinePix);
					if (ol_elem->fEditorElement != slim_pix_nil)
						inline_pix = TPageEditor_ElementBoxPix(editor, ol_elem->fEditorElement);
					else
						inline_pix = slim_pix_nil;
					TPageOutline_UnlocateItem(outline, page_frame->fOutlinePix);
					if (inline_pix != slim_pix_nil) {
						if (in_fb_pix != slim_pix_nil) {
							inline_item = TPageEditor_LocateItem(editor, inline_pix);
							complete = TPageEditor_IsAncestorOf(editor, in_fb_pix, inline_item->fParagraphItem);
							TPageEditor_UnlocateItem(editor, inline_pix);
						} else {
							complete = slim_true;
						}
						if (complete) {
							style_ex = TPageEditor_LocateInlineStyleEx(editor, inline_pix);
							width = style_ex->fWidth;
							height = style_ex->fHeight;
							TPageEditor_UnlocateInlineStyleEx(editor, inline_pix);
							TBrowserPane_AWSResizeInsidePane(page_frame->fBrowserPane, width, height);
						}
					} else {
						TPageDepot_HidePageFrame(depot, pix);
					}
				}
				page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_DESELECTING;
			}
			TPageDepot_UnlockItem(depot, pix);
		}
	}
}

void
TBrowserPane_GetIFrameVirtualSize(TBrowserPane *self, slim_int *out_width, slim_int *out_height)
{
	TPageDepot *depot;
	TPageFrame *page_frame;

	*out_width = -1;
	*out_height = -1;
	if ((self->fPaneFlag & SLIM_PANE_IFRAMEROOT) == SLIM_FLAG_NONE
		|| self->fPageFramePix == slim_pix_nil
		|| TBrowserWindow_SelectedPane(self->fBrowserWindow) == self)
		return;

	depot = &self->fParent->fPageDepot;
	if ((depot->fFlag & (SLIM_DEPOT_STARTED|SLIM_DEPOT_WAIT_RESTART)) == SLIM_DEPOT_STARTED) {
		page_frame = TPageDepot_LocateItem(depot, self->fPageFramePix);
		if (page_frame->fForcedWidth >= 0 ||
			((page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME) != SLIM_FLAG_NONE) &&
			 (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FILL_WIDTH) == SLIM_FLAG_NONE) {
			*out_width = page_frame->fComputedWidth;
		}
		if (page_frame->fForcedHeight >= 0 ||
			(page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME) != SLIM_FLAG_NONE) {
			*out_height = page_frame->fComputedHeight;
		}
		TPageDepot_UnlocateItem(depot, self->fPageFramePix);
	}
}

SLIM_API slim_bool
TBrowserPane_IsImageSelectMode(TBrowserPane *self)
{
	TPageEditor *editor;

	if (!TBrowserPane_IsStarted(self))
		return slim_false;

	editor = TBrowserPane_PageEditor(self);
	return (TPageEditor_IsSelectImageMode(editor)? slim_true: slim_false);
}

slim_bool
TBrowserPane_CheckColumnRenderingRevalidation(TBrowserPane *self)
{
	TPageLayout *layout;
	slim_int old_clmn_w, new_clmn_w, viewport_w, viewport_h, rb_w, rb_h, vscrollbar_w, hscrollbar_h;

	if (!TBrowserPane_ColumnRendering(self))
		return slim_false;
	
	layout = TPageEditor_PageLayout(TBrowserPane_PageEditor(self));
	TPageLayout_GetPaneGeometryX(layout, &viewport_w, &viewport_h, &rb_w, &rb_h, &vscrollbar_w, &hscrollbar_h, slim_false);
	new_clmn_w = TPageLayout_CalcColumnRenderingAvailWidth(layout, viewport_w);
	old_clmn_w = TPageLayout_ColumnRenderingAvailWidth(layout);
	if (old_clmn_w != new_clmn_w)
		return slim_true;
	else
		return slim_false;
}

#ifdef SLIM_CONFIG_USE_PLATE
slim_bool
TBrowserPane_PrepareTranslucentDrawContext(TBrowserPane *self, TRect *in_r, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc)
{
	TPWSContext *pws_ctx;
	TAWSPane pane;

	pws_ctx = TBrowserWindow_PWSContext(self->fBrowserWindow);
	pane = TBrowserPane_AWSPane(self);
	return TPWSContext_PrepareTranslucentDrawContext(pws_ctx, pane, in_r, in_opacity, inout_dc);
}

void
TBrowserPane_TidyTranslucentDrawContext(TBrowserPane *self, slim_decimal_fixed_point in_opacity, TAWSDrawContext *inout_dc)
{
	TPWSContext *pws_ctx;
	TAWSPane pane;

	pws_ctx = TBrowserWindow_PWSContext(self->fBrowserWindow);
	pane = TBrowserPane_AWSPane(self);
	TPWSContext_TidyTranslucentDrawContext(pws_ctx, pane, in_opacity, inout_dc);
}
#endif

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
/* virus check */
slim_bool
TBrowserPane_CanOmitVirusCheck(TBrowserPane *self)
{
	if(self->fClass->fCanOmitVirusCheck)
		return (*self->fClass->fCanOmitVirusCheck)(self);

	if(self->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_VIEWERMODE)
		return slim_true;

	if (self->fContent &&
		TContent_CheckMultiContentClassID(self->fContent, SLIM_MULTICONT_CLSID_PAGESAVE))
		return slim_true;

	return slim_false;
}
#endif

#ifdef SLIM_CONFIG_DEBUG
void
TBrowserPane_DebugOutStatistics(TBrowserPane *self)
{
	TPageOutline *outline = TBrowserPane_PageOutline(self);
	TPageDepot *depot = &self->fPageDepot;
	TPageLayout *layout = &self->fPageLayout;
	TPageEditor *editor = &layout->fPageEditor;

	if (!TBrowserPane_IsStarted(self)) {
		SLIM_DP(("pane is not started."));
		return;
	}

	SLIM_DP((""));
	if (outline) {
		TContent content = self->fContent;
		if (content) {
			SLIM_DP(("ContentString: %d/%d(%d%%)", TPageOutline_ContentStringLen(outline), TContent_ContentLength(content),
				TContent_ContentLength(content) ? (TPageOutline_ContentStringLen(outline)) * 100 / TContent_ContentLength(content) : 0));
		}
		SLIM_DPW(("TPageOutline: "));
		SLIM_D(TPageOutline_DebugOutStatistics(outline, slim_true));
	}
	if (TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED)) {
		SLIM_DPW(("TPageDepot: "));
		SLIM_D(TPageDepot_DebugOutStatistics(depot, slim_true));
		SLIM_DPW(("TElementSyle: "));
		SLIM_D(TElementStyleVarBag_DebugOutStatistics(&depot->fElementStyleClass.fVarBag, slim_true));
		SLIM_DPW(("TCSSDict: "));
		SLIM_D(TCSSDictVarBag_DebugOutStatistics(&depot->fCSSParser.fDict.fVarBag, slim_true));
	}
	if (layout->fFlag & SLIM_LAYOUT_STARTED) {
		SLIM_DPW(("TPageEditorStyleEx: "));
		SLIM_D(TEditorStyleExVarBag_DebugOutStatistics(&editor->fVarBag, slim_true));
		SLIM_DPW(("TPageEditor: "));
		SLIM_D(TPageEditor_DebugOutStatistics(editor, slim_true));
		SLIM_D(TPageEditor_DumpItems(editor));
	}
	if (outline) {
		SLIM_D(TPageOutline_DumpContentStringFreeList(outline));
	}
#ifdef SLIM_CONFIG_TICKCOUNT_DEBUG
	{
		slim_int state, module, sum[SLIM_PANE_MODULES], sum2, elapsed;
		slim_memset(&sum[0], 0, sizeof(sum));
		SLIM_DP(("            DEPOT   NETDOC PAGEMAKE   LAYOUT""     TOTAL"));
		for(state = 0; state < SLIM_PANE_STATES; state++) {
			sum2 = 0;
			SLIM_DPW(("state %1d: ", state));
			for(module = 0; module < SLIM_PANE_MODULES; module++) {
				elapsed = self->fTickCount[module].fElapsedTime[state];
				SLIM_DPW(("%8d ", elapsed));
				sum[module] += elapsed;
				sum2 += elapsed;
			}
			SLIM_DP(("|%8d", sum2));
		}
		SLIM_DP(("--------------------------------------------""----------"));
		sum2 = 0;
		SLIM_DPW(("TOTAL  : "));
		for(module = 0; module < SLIM_PANE_MODULES; module++) {
			SLIM_DPW(("%8d ", sum[module]));
			sum2 += sum[module];
		}
		SLIM_DP(("|%8d", sum2));
	}
#endif
	{
		TPageMaker *pmaker = TBrowserPane_PageMaker(self);
		if (pmaker->fClass && pmaker->fClass->fPageMakerType == SLIM_PAGEMAKER_HTML_CSS) {
			THTMLPageMaker_DebugDumpMutateManager((THTMLPageMaker*)pmaker);
		}
	}
}

void
TBrowserPane_DebugChangeDrawBorder(TBrowserPane *self)
{
	TPageEditor *editor;

	if (!TBrowserPane_IsStarted(self))
		return;

	editor = TBrowserPane_PageEditor(self);
	if (editor->fEditorFlag & SLIM_EDITOR_DEBUG_DRAWBORDER)
		editor->fEditorFlag &= ~SLIM_EDITOR_DEBUG_DRAWBORDER;
	else
		editor->fEditorFlag |= SLIM_EDITOR_DEBUG_DRAWBORDER;
	TPageEditor_Draw(editor, slim_nil);		
}

void
TBrowserPane_DebugChangeRandomBGColor(TBrowserPane *self)
{
	TPageEditor *editor;

	if (!TBrowserPane_IsStarted(self))
		return;

	editor = TBrowserPane_PageEditor(self);
	if (editor->fClass->fFlag & SLIM_EDITOR_FLAG_DEBUG_RANDOMBGCOLOR)
		editor->fClass->fFlag &= ~SLIM_EDITOR_FLAG_DEBUG_RANDOMBGCOLOR;
	else
		editor->fClass->fFlag |= SLIM_EDITOR_FLAG_DEBUG_RANDOMBGCOLOR;
	TPageEditor_Draw(editor, slim_nil);
}
#endif

#ifdef SLIM_CONFIG_DEBUG
slim_int
TBrowserPane_GetInclusionSource(TBrowserPane *self, slim_bool in_include_root_content, slim_char *in_delim, slim_char *out_buf)
{
	TPageDepot *depot;
	slim_pix pix;
	TPageInclusion *inclusion;
	slim_int buf_len, len, delim_len;
	slim_vhandle vhandle;
	TURLString url;
	TContent content;

	if (!TBrowserPane_IsStarted(self))
		return -1;

	depot = TBrowserPane_PageDepot(self);
	if (!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return -1;
	delim_len = slim_strlen(in_delim);
	buf_len = 0;
	if (in_include_root_content) {
		content = self->fContent;
		url = (content && TContent_IsContentAvail(content)) ? TContent_URL(content) : slim_nil;
		if (url) {
			len = slim_format_fs(out_buf, url);
			if (out_buf) out_buf += len;
			buf_len += len;
			len = slim_format_ss(out_buf, in_delim, delim_len);
			if (out_buf) out_buf += len;
			buf_len += len;
			vhandle = TContent_Content(content);
			len = slim_format_ss(out_buf, slim_vhandle_locate(vhandle), TContent_CurrentLength(content));
			slim_vhandle_unlocate(vhandle);
			if (out_buf) out_buf += len;
			buf_len += len;
			len = slim_format_ss(out_buf, in_delim, delim_len);
			if (out_buf) out_buf += len;
			buf_len += len;
		}
	}
	pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
	while (pix) {
		inclusion = TPageDepot_LocateItem(depot, pix);
		switch(inclusion->fInclusionType) {
		case SLIM_PAGEINCL_TYPE_SCRIPT:
		case SLIM_PAGEINCL_TYPE_STYLESHEET:
			if (!inclusion->fRequestURL || !inclusion->fContent)
				break;
			if (!TContent_IsContentAvail(inclusion->fContent))
				break;
			len = slim_format_fs(out_buf, inclusion->fRequestURL);
			if (out_buf) out_buf += len;
			buf_len += len;
			len = slim_format_ss(out_buf, in_delim, delim_len);
			if (out_buf) out_buf += len;
			buf_len += len;

			vhandle = TContent_Content(inclusion->fContent);
			len = slim_format_ss(out_buf, slim_vhandle_locate(vhandle), TContent_CurrentLength(inclusion->fContent));
			slim_vhandle_unlocate(vhandle);
			if (out_buf) out_buf += len;
			buf_len += len;
			len = slim_format_ss(out_buf, in_delim, delim_len);
			if (out_buf) out_buf += len;
			buf_len += len;
			break;
		}
		TPageDepot_UnlocateItem(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	return buf_len;
}
#endif

#ifdef SLIM_CONFIG_DEBUG
static slim_pix
THTMLPageMaker_FindNodeByElement(THTMLPageMaker *self, slim_pix in_element_pix)
{
	TPageOutline *outline = TPageMaker_PageOutline(self);
	slim_pix root_pix, pix;
	TPageOutlineTraverse trav;
	slim_int dir;

	if (in_element_pix == slim_pix_nil)
		return slim_pix_nil;

	root_pix = TPageOutline_Root(outline);
	if (root_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageOutlineTraverse_Initialize(&trav, root_pix, SLIM_DOWN);
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			if (THTMLPageMaker_NodeEditorPix(self, pix) == in_element_pix)
				return pix;
		}
	}
	return slim_pix_nil;
}

slim_int
TBrowserPane_MakeSelectedSourceString(TBrowserPane *self, TString *out_string)
{
	TPageEditor *editor;
	slim_pix head_pix, tail_pix, element_pix, tmp_pix;
	TPageOutline *outline;
	TPageMaker *pmaker;
	slim_int err, cmp;

	if (!TBrowserPane_IsStarted(self))
		return SLIM_E_GENERIC;
	pmaker = TBrowserPane_PageMaker(self);
	if (!pmaker->fClass || pmaker->fClass->fPageMakerType != SLIM_PAGEMAKER_HTML_CSS)
		return SLIM_E_GENERIC;

	editor = TBrowserPane_PageEditor(self);
	if (TEditorSelection_IsEmpty(&editor->fCurrentSelection))
		return SLIM_E_NOTFOUND;

	element_pix = editor->fCurrentSelection.fHead.fPix;
	head_pix = THTMLPageMaker_FindNodeByElement((THTMLPageMaker*)pmaker, element_pix);
	if (!head_pix)
		return SLIM_E_NOTFOUND;
	element_pix = editor->fCurrentSelection.fTail.fPix;
	tail_pix = THTMLPageMaker_FindNodeByElement((THTMLPageMaker*)pmaker, element_pix);
	if (!tail_pix)
		return SLIM_E_NOTFOUND;
	outline = TBrowserPane_PageOutline(self);

	cmp = TPageOutline_NodeCmp(outline, head_pix, SLIM_DOWN, tail_pix, SLIM_UP);
	SLIM_ASSERT(cmp != SLIM_NODE_CMP_DIFFERENT_TREE);
	if (cmp == SLIM_NODE_CMP_FOLLOWING) {
		tmp_pix = tail_pix;
		tail_pix = head_pix;
		head_pix = tmp_pix;
	}
	err = TPageOutline_MakeSerializedHTMLString(outline, head_pix, tail_pix, SLIM_OUTLINE_SERIALIZE_INCLUDESELF, out_string);
	return err;
}

void
TBrowserPane_DebugDump(TBrowserPane *self)
{
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	slim_int depth, dir;

	TBrowserPaneTraverse_Initialize(&trav, self, SLIM_DOWN);
	pane = self;
	depth = 0;
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, self, SLIM_UP))
			break;
		depth += TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		if (dir == SLIM_DOWN) {
			TURLString url;
			slim_char *s;
			SLIM_DPW(("%2d:(%8x) ", depth, pane));
			url = (pane->fContent) ? TContent_URL(pane->fContent) : slim_nil;
			if (url) {
				s = TURLString_Lock(url);
				SLIM_DPW(("url:%s ", s));
				TURLString_Unlock(url);
			}
			if (pane->fNameStr) {
				s = TFixedString_Lock(pane->fNameStr);
				SLIM_DPW(("name:%s ", s));
				TFixedString_Unlock(pane->fNameStr);
			}
			SLIM_DP((" "));
			SLIM_DPW(("   flag:%8x content:%8x ", pane->fPaneFlag, pane->fContent));
			SLIM_DPW(("nextflag:%8x nextcontent:%8x ", pane->fNextFlag, pane->fNextContent));
			SLIM_DPW(("framepix:%8x pageframepix:%8x ", pane->fFramePix, pane->fPageFramePix));
			SLIM_DP((" "));
		}
	}

}
#endif

#define TRect_IsHeadInRect(self, r) \
	((r)->fX < (self)->fX && (self)->fX < (r)->fX + (r)->fWidth && \
	(r)->fY <= (self)->fY && (self)->fY + (self)->fHeight <= (r)->fY + (r)->fHeight)

static slim_bool
TPageEditor_AdjustScrollAmountToText(TPageEditor *self, TRect *in_search_rect, TRect *in_line_rect,
									 slim_int in_margin, slim_int in_left_x, slim_int *inout_adjusted_dx)
{
	slim_int dx, adjusted_dx;
	TPageLayout *layout;

	layout = TPageEditor_PageLayout(self);

	/* exclude short text */
	if (*inout_adjusted_dx > 0) {
		if (in_line_rect->fX + in_line_rect->fWidth <
			layout->fDisplayLeft + layout->fColumnRenderingAvailWidth + in_margin)
			return slim_false;
	} else {
		if (in_line_rect->fX + in_line_rect->fWidth <
			layout->fDisplayLeft + layout->fColumnRenderingAvailWidth + in_margin + *inout_adjusted_dx)
			return slim_false;
	}
	/* check text starting position */
	if (!TRect_IsHeadInRect(in_line_rect, in_search_rect))
		return slim_false;

	dx = SLIM_ABS(*inout_adjusted_dx);
	adjusted_dx = SLIM_ABS(in_line_rect->fX - in_left_x - in_margin);
	if (adjusted_dx < dx) {
		if (*inout_adjusted_dx > 0)
			*inout_adjusted_dx = adjusted_dx;
		else
			*inout_adjusted_dx = (-1) * adjusted_dx;
		return slim_true;
	} else {
		return slim_false;
	}
}
/*
  T.B.D
  Use in_top_y, inout_dy for vertical adjustment.
 */
static slim_bool
TPageEditor_GetStickNaviScrollAmount(TPageEditor *self, slim_pix in_para_pix, slim_int in_para_x,
									 slim_int in_para_y, TRect *in_search_rect, slim_int in_left_x,
									 slim_int *inout_dx, slim_int in_top_y, slim_int *inout_dy,
									 TRect *out_adjust_rect)
{
	TEditorItem *item;
	slim_int dx, margin;
	slim_pix pix;
	TRect line_rect;
	slim_bool ret, is_adjusted;

	if (TPageEditor_IsEmptyParagraph(self, in_para_pix))
		return slim_false;
		
	dx = *inout_dx;
	margin = TBrowserPane_CanvasMarginWidth(self->fPane);
	ret = is_adjusted = slim_false;

	item = TPageEditor_LocateItem(self, in_para_pix);
	pix = TPageEditor_FirstChild(self, item->uParagraph.fLineList);
	TPageEditor_UnlocateItem(self, in_para_pix);
	
	while (pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		line_rect = item->uLine.fRect;
		TRect_Offset(&line_rect, in_para_x, in_para_y);
		ret = TPageEditor_AdjustScrollAmountToText(self, in_search_rect, &line_rect,
												   margin, in_left_x, &dx);
		if (ret) {
			is_adjusted = slim_true;
			*out_adjust_rect = line_rect;
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_NextItem(self, pix);
	}
	*inout_dx = dx;
	return is_adjusted;
}

#define SLIM_STICK_NAVI_STACK_SIZE (64)

slim_bool
TBrowserPane_GetStickNaviScrollAmount(TBrowserPane *self, slim_int in_left_x, slim_int *inout_dx,
									  slim_int in_top_y, slim_int *inout_dy, TRect *out_rect)
{
	slim_pix pix;
	slim_int dir, search_rect_x, dx, dy, margin, stack_x[SLIM_STICK_NAVI_STACK_SIZE],
		stack_y[SLIM_STICK_NAVI_STACK_SIZE], depth, visibility;
	slim_bool do_xsearch, do_ysearch, ret, is_adjusted;
	TRect search_rect, adjusted_rect, view_rect, target_rect;
	TPageEditor *editor;
	TPageLayout *layout;
	TTreeTraverse trav;
	TEditorItem *item;
	TEditorStyle_BlockEx *style_ex;
	TEditorBlockInfoEx *block_info_ex;
	TEditorParagraphInfoEx *para_info_ex;
	TEditorStyle_BlockDisplayEx *block_disp_style_ex;
	TEditorStyle_TCellDisplayEx *tcell_disp_style_ex;
	
	editor = TBrowserPane_PageEditor(self);
	layout = TPageEditor_PageLayout(editor);
	margin = TBrowserPane_CanvasMarginWidth(self);
	dx = dy = 0;
	TRect_SetXYWH(&adjusted_rect, 0, 0, 0, 0);

	if (inout_dx && *inout_dx != 0) {
		do_xsearch = slim_true;
		dx = *inout_dx;
	} else {
		do_xsearch = slim_false;
	}

	if (inout_dy && *inout_dy != 0) {
		do_ysearch = slim_true;
		dy = *inout_dy;
	} else {
		do_ysearch = slim_false;
	}

	if (!do_xsearch && !do_ysearch)
		return slim_false;

	if (do_xsearch) {
		if (0 < dx) {
			search_rect_x = in_left_x + margin;
		} else {
			search_rect_x = in_left_x + dx + margin;
		}
		TRect_SetXYWH(&search_rect, search_rect_x, in_top_y,
					  SLIM_ABS(dx), layout->fViewPortHeight);
	}
	if (do_ysearch) {
		/* T.B.D */
	}

	is_adjusted = slim_false;
	depth = 1;
	slim_memset(stack_x, 0, sizeof(stack_x));
	slim_memset(stack_y, 0, sizeof(stack_y));
	TRect_SetXYWH(&view_rect, layout->fDisplayLeft, layout->fDisplayTop,
				  layout->fColumnRenderingAvailWidth, layout->fViewPortHeight);
	TTreeTraverse_Initialize(&trav, editor->fContextRoot, SLIM_DOWN);
	for (;;) {
		if (TTreeTraverse_Visited(&trav, editor->fContextRoot, SLIM_UP))
			break;
		depth += TPageEditorTraverse_Next(&trav, &editor->fTree.fBase, &pix, &dir);
		if (dir != SLIM_DOWN)
			continue;
		if (SLIM_STICK_NAVI_STACK_SIZE <= depth) {
			TPageEditorTraverse_SkipDescendants(&trav);
			continue;
		}
		item = TPageEditor_LocateItem(editor, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			stack_x[depth] = stack_y[depth] = 0;
			TPageEditor_TransCoordToDoc(editor, pix, &stack_x[depth], &stack_y[depth]);
			goto next_item;
		case SLIM_EDITOR_TYPEID_BLOCK:
			block_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, pix);
			visibility = block_disp_style_ex->fVisibility;
			TPageEditor_UnlocateBlockDisplayStyleEx(editor, pix);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditorTraverse_SkipDescendants(&trav);
				goto next_item;
			}
			stack_x[depth] = stack_x[depth - 1] + item->uBlock.fRect.fX;
			stack_y[depth] = stack_y[depth - 1] + item->uBlock.fRect.fY;
			if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
				style_ex = TPageEditor_LocateBlockStyleEx(editor, pix);
				stack_x[depth] += style_ex->fRelX;
				stack_y[depth] += style_ex->fRelY;
				TPageEditor_UnlocateBlockStyleEx(editor, pix);
			}
			TRect_SetXYWH(&target_rect, stack_x[depth], stack_y[depth],
						  item->uBlock.fRect.fWidth, item->uBlock.fRect.fHeight);
			if (item->uBlock.fInfoEx) {
				block_info_ex = TPageEditor_LocateItem(editor, item->uBlock.fInfoEx);
				TRect_InsetEdges(&target_rect, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
								 -block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
				TPageEditor_UnlocateItem(editor, item->uBlock.fInfoEx);
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			stack_x[depth] = stack_x[depth - 1] + item->uParagraph.fRect.fX;
			stack_y[depth] = stack_y[depth - 1] + item->uParagraph.fRect.fY;
			TRect_SetXYWH(&target_rect, stack_x[depth], stack_y[depth],
						  item->uParagraph.fRect.fWidth, item->uParagraph.fRect.fHeight);
			if (item->uParagraph.fInfoEx) {
				para_info_ex = TPageEditor_LocateItem(editor, item->uParagraph.fInfoEx);
				TRect_InsetEdges(&target_rect, -para_info_ex->fUnderhangHeight, -para_info_ex->fOverhangWidth,
								 -para_info_ex->fOverhangHeight, -para_info_ex->fUnderhangWidth);
				TPageEditor_UnlocateItem(editor, item->uParagraph.fInfoEx);
			}
			break;
		case SLIM_EDITOR_TYPEID_TABLE:
			if (item->uTable.fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditorTraverse_SkipDescendants(&trav);
				goto next_item;
			}
			stack_x[depth] = stack_x[depth - 1] + item->uTable.fRect.fX;
			stack_y[depth] = stack_y[depth - 1] + item->uTable.fRect.fY;
			TRect_SetXYWH(&target_rect, stack_x[depth], stack_y[depth],
						  item->uTable.fRect.fWidth, item->uTable.fRect.fHeight);
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			tcell_disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(editor, pix);
			visibility = tcell_disp_style_ex->fVisibility;
			TPageEditor_UnlocateTCellDisplayStyleEx(editor, pix);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditorTraverse_SkipDescendants(&trav);
				goto next_item;
			}
			stack_x[depth] = stack_x[depth - 1] + item->uTCell.fRect.fX;
			stack_y[depth] = stack_y[depth - 1] + item->uTCell.fRect.fY;
			TRect_SetXYWH(&target_rect, stack_x[depth], stack_y[depth],
						  item->uTCell.fRect.fWidth, item->uTCell.fRect.fHeight);
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (item->uTCaption.fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditorTraverse_SkipDescendants(&trav);
				goto next_item;
			}
			stack_x[depth] = stack_x[depth - 1] + item->uTCaption.fRect.fX;
			stack_y[depth] = stack_y[depth - 1] + item->uTCaption.fRect.fY;
			TRect_SetXYWH(&target_rect, stack_x[depth], stack_y[depth],
						  item->uTCaption.fRect.fWidth, item->uTCaption.fRect.fHeight);
			break;
		default:
			stack_x[depth] = stack_x[depth - 1];
			stack_y[depth] = stack_y[depth - 1];
			goto next_item;
		}
		/* pruning */
		if (!TRect_IntersectRect(&view_rect, &target_rect, slim_nil)) {
			TPageEditorTraverse_SkipDescendants(&trav);
			goto next_item;
		}
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			ret = TPageEditor_GetStickNaviScrollAmount(editor, pix, stack_x[depth], stack_y[depth],
													   &search_rect, in_left_x, &dx, in_top_y,
													   &dy, &adjusted_rect);
			if (ret)
				is_adjusted = slim_true;
		}
next_item:
		TPageEditor_UnlocateItem(editor, pix);
	}

	if (do_xsearch) {
		if (dx == 0 || SLIM_ABS(dx) > SLIM_ABS(*inout_dx)) {
			SLIM_ASSERT(slim_false);
		} else {
			*inout_dx = dx;
		}
	}
	if (do_ysearch) {
		if (dy == 0 || SLIM_ABS(dy) > SLIM_ABS(*inout_dy)) {
			SLIM_ASSERT(slim_false);
		} else {
			*inout_dy = dy;
		}
	}
	if (out_rect)
		*out_rect = adjusted_rect;
	return is_adjusted;
}

static TBrowserPane *
TBrowserPane_GetParentPaneIncludingOtherWindows(TBrowserPane *self)
{
	TBrowserPane *pane;

	pane = self->fParent;

	if (pane == slim_nil) {
		pane = self->fOpener;
	}
	return pane;
}

TURLString
TBrowserPane_GetPaneDomainURL(TBrowserPane *self)
{
	TPageDepotScriptEngine *engine;
	TBrowserPane *parent;
	TURLString url, sopurl;
	TPageDepot *depot;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	TBrowser *browser;

	if (self == slim_nil) {
		return slim_nil;
	}

	depot = TBrowserPane_PageDepot(self);
	browser = TBrowserPane_Browser(self);
	engine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	sopurl = slim_nil;

	if (engine != slim_nil && engine->fContext != slim_nil
		&& engine->fDOMBind.fSOPURL != slim_nil) {
		/* It has bind to a window object */
		sopurl = URLString_NewUS(engine->fDOMBind.fSOPURL);
	} else {
		if (self->fContent != slim_nil) {
			url = TContent_URL(self->fContent);
			TURLString_MakeCanonicalRootURL(url, TBrowser_URLSchemeInfoClass(browser), &sopurl);
		} else {
			return slim_nil;
		}
	}

	if (sopurl == slim_nil) {
		/* memory error */
		return slim_nil;
	}
	
	URLSchemeInfo_SplitURL(TBrowser_URLSchemeInfoClass(browser),
					TURLString_Lock(sopurl), TURLString_Length(sopurl), ss);
	
	if (ss[SLIM_SPLITURL_HOST].len == 0) {
		/* No domain for self, inhrit from parent */
		parent = TBrowserPane_GetParentPaneIncludingOtherWindows(self);
		if (parent != slim_nil) {
			TURLString_Unlock(sopurl);
			TURLString_Delete(sopurl);
			return TBrowserPane_GetPaneDomainURL(parent);
		}
	}
	TURLString_Unlock(sopurl);
	return sopurl;
}

static slim_bool
TBrowserPane_DefaultCheckSameOriginPolicy(TBrowserPane *self, TBrowserPane *in_target_pane)
{
	TPageDepotScriptEngine *engine, *target_engine;
	TURLString url, target_url;
	slim_bool thread_override, target_override;

	SLIM_ASSERT(self != slim_nil && in_target_pane != slim_nil);
	if (self->fContent == slim_nil || in_target_pane->fContent == slim_nil) {
		return slim_true;
	}

	target_engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(in_target_pane), SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	if (target_engine != slim_nil && target_engine->fContext != slim_nil && target_engine->fDOMBind.fSOPURL != slim_nil) {
		target_url = target_engine->fDOMBind.fSOPURL;
		target_override = TDOMBind_IsDomainManualOverride(&target_engine->fDOMBind);
	} else {
		target_url = TContent_URL(in_target_pane->fContent);
		target_override = slim_false;
	}
	SLIM_ASSERT(target_url != slim_nil);

	if (TURLString_IsAboutBlank(target_url)) {
		return slim_true;
	}

	engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(self), SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	if (target_engine != slim_nil && engine != slim_nil && engine->fContext != slim_nil && engine->fDOMBind.fSOPURL != slim_nil) {
		url = engine->fDOMBind.fSOPURL;
		thread_override = TDOMBind_IsDomainManualOverride(&target_engine->fDOMBind);
	} else {
		url = TContent_URL(self->fContent);
		thread_override = slim_false;
	}
	SLIM_ASSERT(url != slim_nil);

	if ((!target_override && thread_override) || (target_override && !thread_override)) {
		return slim_false;
	}

	return TURLString_CompareUS(url, target_url, SLIM_URLSS_CMP_SCHEME|SLIM_URLSS_CMP_HOST|SLIM_URLSS_CMP_PORT);
}

static slim_bool
TBrowserPane_CheckSameOriginPolicy(TBrowserPane *self, TBrowserPane *in_target_pane)
{
	if (self->fClass->fCheckSameOriginPolicyProc) {
		return (*self->fClass->fCheckSameOriginPolicyProc)(self, in_target_pane);
	} else {
		return TBrowserPane_DefaultCheckSameOriginPolicy(self, in_target_pane);
	}
}

slim_bool
TBrowserPane_IsAllowedToNavigateTo(TBrowserPane *self, TBrowserPane *in_target_pane, slim_bool in_check_opener)
{
	TBrowserPane *search_pane;

	/* the origin of the active document of A is the same as the origin of the active document of B */
	if (TBrowserPane_CheckSameOriginPolicy(self, in_target_pane)) {
		return slim_true;
	}

	/* The browsing context A is a nested browsing context and its top-level browsing context is B */
	if (self->fBrowserWindow->fRootPane == in_target_pane) {
		return slim_true;
	}

	/* The browsing context B is not a top-level browsing context, but there exists an ancestor browsing context of B  whose active document has the same origin as the active document of A (possibly in fact being A itself) */
	search_pane = in_target_pane->fParent;
	while (search_pane) {
		if (TBrowserPane_CheckSameOriginPolicy(self, search_pane)) {
			return slim_true;
		}
		search_pane = search_pane->fParent;
	}

	/* The browsing context B is an auxiliary browsing context and A  is allowed to navigate B's opener browsing context */
	if (in_check_opener && in_target_pane->fOpener) {
		if (TBrowserPane_IsAllowedToNavigateTo(self, in_target_pane->fOpener, slim_false)) {
			return slim_true;
		}
	}

	return slim_false;
}


#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef WIN32
extern TOIPFInstanceID *Oipf_GetOipfInstancePeer(TOIPFContext in_ctx, OipfInstanceType in_type);
TOIPFInstanceID *Oipf_GetOipfInstancePeer(TOIPFContext in_ctx, OipfInstanceType in_type);
#else
TOIPFInstanceID *Oipf_GetOipfInstancePeer(TOIPFContext in_ctx, OipfInstanceType in_type) {return slim_nil;}
#endif 
slim_int OIPFApplicationManager_generateApplicationLoaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application);
slim_int OIPFApplicationManager_generateApplicationUnloaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application);
slim_int OIPFApplicationManager_generateLowMemory(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFDownloadManager_generateDownloadStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_downloadid, OIPFDownloadStateEnum in_state, OIPFDownloadReasonEnum in_reason);
slim_int OIPFApplicationManager_GenerateApplicationLoaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application);
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_int OIPFApplicationManager_GenerateApplicationLoadError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application);
slim_int OIPFSearchManager_GenerateMetadataUpdate(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
slim_int OIPFSearchManager_GenerateMetadataSearch(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
#endif
slim_int OIPFApplicationManager_GenerateApplicationUnloaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application);
slim_int OIPFApplicationManager_GenerateLowMemory(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);


void HbbTV_VideoBroadcast_OnFullScreenChangeCB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GenerateFullScreenChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast));
}

void HbbTV_VideoBroadcast_OnChannelChangeErrorCB(TBrowserPane* in_pane)
{
	/*only for testing SLIM_T("ccid:2")*/
	slim_char* info = SLIM_T("ccid:2");
	OIPFVideoBroadcast_GenerateChannelChangeError(slim_nil, Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), info, OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_ENCRYPTED);
}

void HbbTV_VideoBroadcast_OnChannelChangeSucceededCB(TBrowserPane* in_pane)
{
	/*only for testing SLIM_T("ccid:2")*/
	slim_char* info = SLIM_T("ccid:2");
	OIPFVideoBroadcast_GenerateChannelChangeSucceeded(slim_nil, Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), info);
}

void HbbTV_VideoBroadcast_OnPlayStateChangeCB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GeneratePlayStateChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED, 0);
}

void HbbTV_VideoBroadcast_OnPlayStateChangeErrorCB(TBrowserPane* in_pane)
{
	OIPFVideoBroadCastErrorStateEnum err = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_ENCRYPTED;
	OIPFVideoBroadcast_GeneratePlayStateChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED, err);
}

void HbbTV_VideoBroadcast_OnStreamEventCB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GenerateStreamEvent(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), SLIM_T("onStreamEventURL"), SLIM_T("onStreamEventName"), SLIM_T("onStreamEventdata"), SLIM_T("onStreamEventText"), SLIM_T("onStreamEventstatus"));
}

void HbbTV_VideoBroadcast_OnPlaySpeedChangedCB(TBrowserPane* in_pane)
{
	static slim_double speed = 0;
	if(!speed) speed = slim_random(400) / 100.0f;
	speed += 0.05;
	OIPFVideoBroadcast_GeneratePlaySpeedChanged(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), speed);
}

void HbbTV_VideoBroadcast_OnPlayPositionChangedCB(TBrowserPane* in_pane)
{
	static int position = 0;
	if(!position) position = slim_random(456735);
	OIPFVideoBroadcast_GeneratePlayPositionChanged(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), position++);
}

void HbbTV_VideoBroadcast_OnRecordingEventCB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GenerateRecordingEvent(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), OIPF_VIDEOBROADCAST_RECORDING_NEWLY_SCHEDULED, OIPF_VIDEOBROADCAST_RECORDING_ERROR_UNDEFINED, SLIM_T("recordingId"));
}

void HbbTV_VideoBroadcast_OnProgrammesChangedCB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GenerateProgrammesChanged(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast));
}

void HbbTV_DownloadManager_OnDownloadStateChangeCB(TBrowserPane* in_pane)
{
	slim_char* info = SLIM_T("SAMPLEDOWNLOADID");
	OIPFDownloadManager_GenerateDownloadStateChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceDownloadManager), info, 1, 1);
}

void HbbTV_VideoBroadcast_OnParentalRatingChangeCB(TBrowserPane* in_pane)
{
	slim_char* info = SLIM_T("SAMPLEDOWNLOADID");
	OIPFVideoBroadcast_GenerateParentalRatingChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), SLIM_T("static Content ID"), (slim_opaque *) info, SLIM_T("static DRM System ID"));
}

void HbbTV_VideoBroadcast_OnParentalRatingErrorCB(TBrowserPane* in_pane)
{
	slim_char* info = SLIM_T("SAMPLEDOWNLOADID");
	OIPFVideoBroadcast_GenerateParentalRatingError(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), SLIM_T("static Content ID"), info, SLIM_T("static DRM System ID"));
}

void Hbbtv_onParentalRatingError2CB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GenerateParentalRatingError(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), slim_nil, slim_nil, slim_nil);
}

void Hbbtv_onParentalRatingError3CB(TBrowserPane* in_pane)
{
	OIPFVideoBroadcast_GenerateParentalRatingError(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceVideoBroadcast), SLIM_T("static Content ID 2"), slim_nil, slim_nil);
}

void HbbTV_ApplicationManager_OnLowMemoryCB(TBrowserPane* in_pane)
{
	OIPFApplicationManager_GenerateLowMemory(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceApplicationManager));
}

void HbbTV_ApplicationManager_OnApplicationLoadedCB(TBrowserPane* in_pane)
{
	HbbTVApplicationInfo info;
	OIPFApplicationManager_GenerateApplicationLoaded(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceApplicationManager), &info);
}
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
void HbbTV_ApplicationManager_OnApplicationLoadErrorCB(TBrowserPane* in_pane)
{
	HbbTVApplicationInfo info;
	OIPFApplicationManager_GenerateApplicationLoadError(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceApplicationManager), &info);
}
void HbbTV_SearchManager_OnMetadataUpdateCB(TBrowserPane* in_pane)
{
	OIPFSearchManager_GenerateMetadataUpdate(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceSearchManager));
}
void HbbTV_SearchManager_OnMetadataSearchCB(TBrowserPane* in_pane)
{
	OIPFSearchManager_GenerateMetadataSearch(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceSearchManager));
}
#endif
void HbbTV_ApplicationManager_OnApplicationUnloadedCB(TBrowserPane* in_pane)
{
	HbbTVApplicationInfo info;
	OIPFApplicationManager_GenerateApplicationUnloaded(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceApplicationManager), &info);
}

void Hbbtv_onDRMMessageResultCB(TBrowserPane* in_pane)
{
	slim_char * msgId = SLIM_T("msgId");
	slim_char * resultMsg = SLIM_T("resultMsg");
	slim_int resultCode = 3;
	OIPFDRMAgent_GenerateDRMMessageResult(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceDRMAgent), msgId, resultMsg, resultCode);
}
void Hbbtv_onDRMRightsErrorCB(TBrowserPane* in_pane)
{
	slim_int errorState = 3;
	slim_char * contentId = SLIM_T("contentId");
	slim_char * drmSystemId = SLIM_T("drmSystemId");
	slim_char * rightsIssuerUrl = SLIM_T("rightsIssuerUrl");
	OIPFAVControl_GenerateDRMRightsError(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, /*OipfInstanceDRMAgent*/OipfInstanceAVControl), errorState, contentId, drmSystemId, rightsIssuerUrl);
}
void Hbbtv_onContentPurchaseCB(TBrowserPane* in_pane)
{
	slim_int cpEventId = 3;
	slim_char * drmSystemId = SLIM_T("drmSystemId");
	OIPFDRMAgent_GenerateContentPurchase(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceDRMAgent), cpEventId, drmSystemId);
}
void Hbbtv_onContentPurchaseMessageReceivedCB(TBrowserPane* in_pane)
{
	slim_int messageNb = 3;
	slim_char * messageBytes = SLIM_T("messageBytes");
	slim_char * drmSystemId = SLIM_T("drmSystemId");
	OIPFDRMAgent_GenerateContentPurchaseMessageReceived(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceDRMAgent), messageNb, messageBytes, drmSystemId);
}

/*AV/Control object events*/
void HbbTV_AVControl_OnFullScreenChangeCB(TBrowserPane* in_pane)
{
	OIPFAVControl_GenerateFullScreenChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceAVControl));
}

void HbbTV_AVControl_OnPlayStateChangeCB(TBrowserPane* in_pane)
{
	OIPFAVControl_GeneratePlayStateChange(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceAVControl));
}


void HbbTV_AVControl_OnPlaySpeedChangedCB(TBrowserPane* in_pane)
{
	static slim_double speed = 0;
	if(!speed) speed = slim_random(400)/100.0f;
	speed += 0.05;
	OIPFAVControl_GeneratePlaySpeedChanged(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceAVControl), speed);
}

void HbbTV_AVControl_OnPlayPositionChangedCB(TBrowserPane* in_pane)
{
	static int position = 0;
	if(!position) position = slim_random(456735);
	OIPFAVControl_GeneratePlayPositionChanged(slim_nil,  Oipf_GetOipfInstancePeer(slim_nil, OipfInstanceAVControl), position++);
}


#endif/*SLIM_CONFIG_USE_HBBTV*/


slim_bool
TBrowserPane_IsAllowedToFocusTo(TBrowserPane *self, TBrowserPane *in_target_pane)
{
	/* the origin of the active document of A is the same as the origin of the active document of B */
	if (!TBrowserPane_CheckSameOriginPolicy(self, in_target_pane)) {
		return slim_false;
	}

	/* The browsing context A is a nested browsing context and its top-level browsing context is B */
	if (!TBrowserPane_CheckSameOriginPolicy(self->fBrowserWindow->fRootPane, in_target_pane)) {
		return slim_false;
	}

	return slim_true;
}

TJSContext
TBrowserPane_JSContext(TBrowserPane *in_pane)
{
	TPageDepot *depot;
	TPageDepotScriptEngine *script_engine;

	depot = TBrowserPane_PageDepot(in_pane);
	if (depot == slim_nil) {
		return slim_nil;
	}

	script_engine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	if (script_engine == slim_nil) {
		return slim_nil;
	}

	return (TJSContext)script_engine->fContext;
}

#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
TPaneSessionHistory *
TPaneSessionHistory_New(void)
{
	TPaneSessionHistory *obj;

	obj = slim_memory_alloc (sizeof(TPaneSessionHistory));
	if (!obj) {
		return slim_nil;
	} else {
		obj->fAnyData = slim_nil;
		obj->fPushTitle = slim_nil;
		obj->fPushURL = slim_nil;
		obj->fAnyDataSS = slim_nil;
		obj->fAnyDataType = -1;
		obj->fRefCount = 1;
	}
	return obj;
}

TPaneSessionHistory *
TPaneSessionHistory_Clone(TPaneSessionHistory *self)
{
	self->fRefCount++;
	return self;
}

void
TPaneSessionHistory_Delete(TPaneSessionHistory *self, TBrowser *in_browser)
{
	self->fRefCount--;
	SLIM_ASSERT(self->fRefCount >= 0);
	SLIM_ASSERT(in_browser != slim_nil);
	if (self->fRefCount == 0) {
		if (self->fAnyData) {
			TDOMValue_GCUnlock(&in_browser->fJavaScriptCoreClass, (TDOMValue *)self->fAnyData);
			TDOMValue_SetNull((TDOMValue *)self->fAnyData);
			slim_memory_free(self->fAnyData);
		}
		if (self->fPushTitle) {
			TString_Delete(self->fPushTitle);
		}
		if (self->fPushURL) {
			TURLString_Delete(self->fPushURL);
		}
		if (self->fAnyDataSS) {
			TString_Delete(self->fAnyDataSS);
		}
		slim_memory_free(self);
	}
}

TURLString
TBrowserPane_CurrentSessionHistoryURL(TBrowserPane *self)
{
	THistoryNodePane *pane_node;
	TBrowserHistory *history;
	THistoryEntry *entry;
	slim_pix pane_pix;
	TURLString url = slim_nil;

	SLIM_ASSERT(TBrowserPane_IsSessionHistory(self));
	history = TBrowserPane_History(self);
	entry = TBrowserHistory_LockItem(history, history->fCurrentEntry);
	pane_pix = TBrowserHistory_FindByPane(history, entry->fPaneNode, self);
	if (pane_pix != slim_pix_nil) {
		pane_node = TBrowserHistory_LockItem(history, pane_pix);
		if (pane_node->fSessionHistoryInfo) {
			url = pane_node->fSessionHistoryInfo->fPushURL;
		}
		TBrowserHistory_UnlockItem(history, pane_pix);
	}
	TBrowserHistory_UnlockItem(history, history->fCurrentEntry);
	return url;
}
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */

