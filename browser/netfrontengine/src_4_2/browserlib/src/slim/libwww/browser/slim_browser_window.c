/*
	slim_browser_window.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#include <slim/private/libplate.h>
#endif

/* function */

static slim_bool
TBrowserWindow_NewRootPane(TBrowserWindow *self, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane)
{
	self->fRootPane = BrowserPane_New(self->fClass->fBrowserPaneClass, self, slim_nil, in_aws_pane);
	if (self->fRootPane) {
		TBrowserPane_SetMarginAndScrolling(self->fRootPane, -1, -1, SLIM_LAYOUT_SCROLLING_AUTO);
		self->fRootPane->fAWSSplitter = in_aws_splitter;
		return slim_true;
	}
	return slim_false;
}

static TBrowserPane *
TBrowserWindow_RootIFrame(TBrowserWindow *self, TBrowserPane *in_pane)
{
	TBrowserPane *root_pane, *iframe_pane;

	root_pane = self->fRootPane;
	if (!in_pane)
		return root_pane;
	iframe_pane = in_pane;
	while (iframe_pane != root_pane) {
		if (iframe_pane->fPaneFlag & SLIM_PANE_IFRAMEROOT)
			break;
		iframe_pane = iframe_pane->fParent;
	}
	return iframe_pane;
}

slim_bool
BrowserWindow_Initialize(TBrowserWindowClass *in_class, TBrowserPaneClass *in_pane_class,
						 TBrowserHistoryClass *in_history_class, TBrowserVisitClass *in_visit_class)
{
	in_class->fBrowserPaneClass = in_pane_class;
	in_class->fBrowserHistoryClass = in_history_class;
	in_class->fBrowserWindow = slim_nil;
	in_class->fNextProgressWindow = slim_nil;
	in_class->fFocusScrollAmountH = in_class->fFocusScrollAmountV = -1;  /* default */
	in_class->fTotalContentSizeLimit = -1; /* no limit */

	in_class->fObjectSize = sizeof(TBrowserWindow);
	in_class->fInitProc = slim_nil;
	in_class->fTidyProc = slim_nil;
	in_class->fAWSNotifyFocus = slim_nil;
	in_class->fCheckTotalSize = TBrowserWindow_CheckTotalSize;
	in_class->fCalcProgressInfo = TBrowserWindow_CalcProgressInfo;
	in_class->fProgressProc = slim_nil;

	return TBrowserVisit_Initialize(&in_class->fBrowserVisit, in_visit_class);
}

void
BrowserWindow_Finalize(TBrowserWindowClass *in_class)
{
	SLIM_ASSERT(in_class->fBrowserWindow == slim_nil);
	TBrowserVisit_Finalize(&in_class->fBrowserVisit);
}

slim_bool
TBrowserWindow_Init(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser,
					TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane,
					TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	slim_int inherit, inheritx;

	self->fLocalParamRoot = TBrowser_NewLocalParamRoot(in_browser);
	if(!self->fLocalParamRoot)
		return slim_false;

	inherit = in_parent_window ? in_browser->fPref.fWindowInherits : SLIM_FLAG_NONE;
	inheritx = in_parent_window ? in_browser->fPref.fWindowInheritsX : SLIM_FLAG_NONE;

	self->fClass = in_class;
	self->fPanes = 0;
	self->fMaxPanesPerWindow = ASE_SLIM_CONFIG_BROWSER_MAX_PANES_PER_WINDOW;
	self->fMaxPaneDepth = SLIM_CONFIG_BROWSER_MAX_PANE_DEPTH;
#ifdef SLIM_CONFIG_USE_HBBTV
	self->fOipfApp = slim_pix_nil;
#endif

	self->fApp = in_browser;
	self->fAWSInterface = in_browser->fAWSInterface[in_device_type];
	self->fAWSEmbedInterface = in_browser->fAWSEmbedInterface[in_device_type];
	self->fAWSWindow = in_aws_mainframe;

	self->fDocumentReadingCount = 0;
	self->fDocumentProgressCount = 0;
	self->fTotalContentSizeLimit = in_class->fTotalContentSizeLimit;
	self->fStatus = slim_nil;
	self->fDefaultStatus = slim_nil;
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
	self->fLoading=slim_false;
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
#ifdef STB_PATCHES_240
	self->fDrawCounter = -1;
#endif /* STB_PATCHES_240 */
#ifdef ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD
	self->fUpdateWindow = SLIM_FLAG_NONE;
#endif /* ASE_SLIM_CONFIG_USE_REDUCE_DRAW_FOR_APPENDCHILD */

	self->fWindowFlag = in_browser->fPref.fProgressiveOnlyDisplayed
		? SLIM_BRWIN_FLAG_FORMAT_PROGRESSIVE_FOR_DISPLAY : SLIM_FLAG_NONE;
	TPagePref_Tidy(&self->fWindowPref);

	/* WindowPref flags */
	if (((inherit & SLIM_BRWIN_INHERIT_MAG)	? in_parent_window->fWindowPref.fMag : in_browser->fPref.fMag)
		!= SLIM_FIXED_POINT(1, 1))
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_MAG;
	if (((inherit & SLIM_BRWIN_INHERIT_TEXTMAG)	? in_parent_window->fWindowPref.fTextMag : in_browser->fPref.fTextMag)
		!= SLIM_FIXED_POINT(1, 1))
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_TEXTMAG;
	if ((inherit & SLIM_BRWIN_INHERIT_FITINTOPANE)
			? TBrowserWindow_FitIntoPane(in_parent_window) : in_browser->fPref.fFitIntoPane)
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_FITINTOPANE;
	if (!((inherit & SLIM_BRWIN_INHERIT_TABULAR)
			? TBrowserWindow_DisplayTable(in_parent_window) : in_browser->fPref.fDisplayTable))
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_TABULAR;
	if (!((inherit & SLIM_BRWIN_INHERIT_EMBED)
			? TBrowserWindow_EnableEmbed(in_parent_window) : in_browser->fPref.fEnableEmbed))
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_EMBED;
	if (!in_browser->fPref.fEnableFrameSet)
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET;
	if (!in_browser->fPref.fEnableIFrame)
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_IFRAME;
	if (!((inheritx & SLIM_BRWIN_INHERITX_WORDWRAP)
			? TBrowserWindow_WordWrap(in_parent_window) : in_browser->fPref.fWordWrap))
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_WORDWRAP;
	if (!((inheritx & SLIM_BRWIN_INHERITX_KINSOKU)
			? TBrowserWindow_Kinsoku(in_parent_window) : in_browser->fPref.fKinsoku))
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_DISABLE_KINSOKU;
	if ((inherit & SLIM_BRWIN_INHERIT_SEND_COOKIE)
			? TBrowserWindow_SendCookie(in_parent_window) : in_browser->fPref.fSendCookie)
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_SEND_COOKIE;
	if ((inherit & SLIM_BRWIN_INHERIT_SEND_REFERER)
			? TBrowserWindow_SendReferer(in_parent_window) : in_browser->fPref.fSendReferer)
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_SEND_REFERER;

	/* WindowPref depot flags */
	self->fWindowPref.fDepotFlag = (inherit & SLIM_BRWIN_INHERIT_IMAGE_DISABLES)
		? TBrowserWindow_ImageDisables(in_parent_window) : in_browser->fPref.fImageDisables;
	self->fWindowPref.fDepotFlag |= (inherit & SLIM_BRWIN_INHERIT_CSS_DISABLES)
		? TBrowserWindow_CSSDisables(in_parent_window) : in_browser->fPref.fCSSDisables;
	self->fWindowPref.fDepotFlag |= (inherit & SLIM_BRWIN_INHERIT_SCRIPT_DISABLES)
		? TBrowserWindow_ScriptDisables(in_parent_window) : in_browser->fPref.fScriptDisables;
	if (!((inherit & SLIM_BRWIN_INHERIT_IMAGERECT_ALT)
		? TBrowserWindow_ImageRectAlt(in_parent_window) : in_browser->fPref.fImageRectAlt))
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_DISABLE_IMGRECT_ALT;
#ifdef STB_PATCHES_118 
               if (!((inherit & SLIM_BRWIN_INHERIT_IMAGERECT_FRAME)
                                ? TBrowserWindow_ImageRectFrame(in_parent_window) : in_browser->fPref.fImageRectFrame))
                                self->fWindowPref.fDepotFlag |= SLIM_DEPOT_DISABLE_IMGRECT_FRAME;
                if (!((inherit & SLIM_BRWIN_INHERIT_IMAGE_DISP_LOAD_ICON)
                                ? TBrowserWindow_ImageDisplayLoadingIcon(in_parent_window) : in_browser->fPref.fImageDisplayLoadingIcon))
                                self->fWindowPref.fDepotFlag |= SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON;
#endif /* STB_PATCHES_118 */
	if (!((inherit & SLIM_BRWIN_INHERIT_ANIMATE_IMAGE)
		? TBrowserWindow_AnimateImage(in_parent_window) : in_browser->fPref.fAnimateImage))
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_DISABLE_ANIMATION;
	if (!((inherit & SLIM_BRWIN_INHERIT_BLINK)
		? TBrowserWindow_EnableBlink(in_parent_window) : in_browser->fPref.fEnableBlink))
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_DISABLE_BLINK;
	if (!((inherit & SLIM_BRWIN_INHERIT_MARQUEE)
		? TBrowserWindow_EnableMarquee(in_parent_window) : in_browser->fPref.fEnableMarquee))
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_DISABLE_MARQUEE;
	if ((inherit & SLIM_BRWIN_INHERIT_AUTO_FOCUS)
		? TBrowserWindow_AutoSetFocus(in_parent_window) : in_browser->fPref.fAutoSetFocus)
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_AUTO_SET_FOCUS;
	if (in_browser->fPref.fQueryStartScript)
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_QUERY_START_SCRIPT;
#ifdef SLIM_CONFIG_USE_USERSCRIPT
	if ((inherit & SLIM_BRWIN_INHERIT_ENABLE_USERSCRIPT)
		? TBrowserWindow_EnableUserScript(in_parent_window) : in_browser->fPref.fEnableUserScript)
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_ENABLE_USERSCRIPT;
#endif
#ifdef SLIM_CONFIG_USE_CANVAS
	if ((inherit & SLIM_BRWIN_INHERIT_ENABLE_CANVASELEMENT)
		? TBrowserWindow_EnableCanvasElement(in_parent_window) : in_browser->fPref.fEnableCanvasElement)
		self->fWindowPref.fDepotFlag |= SLIM_DEPOT_ENABLE_CANVASELEMENT;
#endif

	/* WindowPref */
	self->fWindowPref.fMag = (inherit & SLIM_BRWIN_INHERIT_MAG)
		? in_parent_window->fWindowPref.fMag : in_browser->fPref.fMag;
	self->fWindowPref.fTextMag = (inherit & SLIM_BRWIN_INHERIT_TEXTMAG)
		? in_parent_window->fWindowPref.fTextMag : in_browser->fPref.fTextMag;
	self->fWindowPref.fImageMag = (inherit & SLIM_BRWIN_INHERIT_IMAGEMAG)
		? in_parent_window->fWindowPref.fImageMag : in_browser->fPref.fImageMag;
	self->fWindowPref.fMediaTypes = (inherit & SLIM_BRWIN_INHERIT_MEDIA_TYPES)
		? in_parent_window->fWindowPref.fMediaTypes : in_browser->fPref.fCSSMediaTypes;
	self->fWindowPref.fMediaGroups =
		CSSParser_MediaGroups(&in_browser->fPageDepotClass.fCSSParserClass, self->fWindowPref.fMediaTypes);
	self->fWindowPref.fAutoLoadImageBound = (inherit & SLIM_BRWIN_INHERIT_LOAD_IMAGE)
		? TBrowserWindow_AutoLoadImageBound(in_parent_window) : in_browser->fPref.fAutoLoadImageBound;
	self->fWindowPref.fDeleteImageBound = in_browser->fPref.fDeleteImageBound;
	self->fWindowPref.fWaitDecodeImage = in_browser->fPref.fWaitDecodeImage;
	self->fWindowPref.fTableLayout = (inherit & SLIM_BRWIN_INHERIT_TABLE_LAYOUT)
		? TBrowserWindow_TableLayout(in_parent_window) : in_browser->fPref.fTableLayout;
	self->fWindowPref.fBlockHeightPolicy = (inherit & SLIM_BRWIN_INHERIT_BLOCK_HEIGHT_POLICY)
		? TBrowserWindow_BlockHeightPolicy(in_parent_window) : in_browser->fPref.fBlockHeightPolicy;
	self->fWindowPref.fLineHeightPolicy = (inherit & SLIM_BRWIN_INHERIT_LINE_HEIGHT_POLICY)
		? TBrowserWindow_LineHeightPolicy(in_parent_window) : in_browser->fPref.fLineHeightPolicy;
	self->fWindowPref.fCSSDPI = (slim_int)in_browser->fPageDepotClass.fCSSParserClass.fDefaultConvertValue.fDPI;
	self->fWindowPref.fDocTypeMode = (inherit & SLIM_BRWIN_INHERIT_DOCTYPEMODE)
		? TBrowserWindow_DocTypeMode(in_parent_window) : in_browser->fPref.fDocTypeMode;
	self->fWindowPref.fQueryReqInclMask = (inherit & SLIM_BRWIN_INHERIT_REQINCL_MASK)
		? TBrowserWindow_QueryRequestInclMask(in_parent_window) : in_browser->fPref.fQueryRequestInclMask;
	if (inherit & SLIM_BRWIN_INHERIT_MOBILELINKDISCOVERY) {
		self->fWindowPref.fAltLinkMedia = in_parent_window->fWindowPref.fAltLinkMedia;
	} else {
		TBrowserWindow_SetMobileLinkDiscovery(self, in_browser->fPref.fMobileLinkDiscovery);
	}

	/* WindowPref experimental flags */
	self->fWindowPref.fExtFlag = SLIM_FLAG_NONE;
	if (self->fWindowPref.fFlag & SLIM_PAGEPREF_FLAG_FITINTOPANE)
		self->fWindowPref.fExtFlag |= SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT;
	if (self->fWindowPref.fTableLayout == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE)
		self->fWindowPref.fExtFlag |= (SLIM_PAGEPREF_EXFLG_REVISE_POSITION|SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY);
	if (in_browser->fPageDepotClass.fFlag & SLIM_DEPOT_DELETE_IMAGE_CONTENT)
		self->fWindowPref.fExtFlag |= SLIM_PAGEPREF_EXFLG_DELETE_IMAGE_CONTENT;
	self->fWindowPref.fCSSPreferredMediaType = SLIM_FLAG_NONE;
	self->fWindowPref.fBlockWidthPolicy = SLIM_PREF_BLOCKWIDTHPOLICY_NORMAL;
	self->fWindowPref.fLuminanceThreshold = 0;
	self->fWindowPref.fMinFontSize = 0;
	self->fWindowPref.fMaxFontSize = SLIM_INT_MAX;
 	self->fWindowPref.fFrameWidthPolicy = SLIM_PREF_FRAMEWIDTHPOLICY_NORMAL;
 	self->fWindowPref.fFrameHeightPolicy = SLIM_PREF_FRAMEHEIGHTPOLICY_NORMAL;
 	self->fWindowPref.fIFrameWidthPolicy = SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL;
 	self->fWindowPref.fIFrameHeightPolicy = SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL;
	self->fWindowPref.fCanvasMarginWidth = in_browser->fPref.fCanvasMarginWidth;
	self->fWindowPref.fCanvasMarginHeight = in_browser->fPref.fCanvasMarginHeight;

	if (!TBrowserWindow_NewRootPane(self, in_aws_splitter, in_aws_pane)){
		TBrowser_DeleteLocalParamRoot(in_browser, self->fLocalParamRoot);
		return slim_false;
	}
	self->fFocusedPane = self->fRootPane;
	self->fMouseDownPane = slim_nil;
	self->fMouseMovePane = slim_nil;
	self->fCursorPane = slim_nil;
	self->fTextSelectionPane = slim_nil;
	self->fSelectedPane = slim_nil;
	self->fPendingSelectedPane = slim_nil;

#ifdef STB_PATCHES_118 
#ifdef STB_PATCHES_124 
    if (in_browser->fPref.fImageDisplayLoadingIcon)
		in_browser->fPref.fSimpleImagePlaceHolder=0;
#endif
#endif
	TBrowserWindow_SetImagePlaceHolderSimpleSettings(self, in_browser->fPref.fSimpleImagePlaceHolder);

	if (!TBrowserHistory_Initialize(&self->fHistory, in_class->fBrowserHistoryClass, in_browser, self)) {
		TBrowserPane_Tidy(self->fRootPane, SLIM_PANE_TIDY_DELETE);
		TBrowser_DeleteLocalParamRoot(in_browser, self->fLocalParamRoot);
		return slim_false;
	}

	TBrowserWindowProgressInfo_Initialize(&self->fProgressInfo);

#ifdef SLIM_CONFIG_USE_TINYHTML
	self->fBrowsingMode = (inherit & SLIM_BRWIN_INHERIT_BROWSING_MODE)
		? TBrowserWindow_BrowsingMode(in_parent_window) : TBrowser_BrowsingMode(in_browser);
#endif

#ifdef SLIM_CONFIG_DEBUG
	TOpaqueList_Initialize(&self->fDebugURLList);
#endif	

	/* chain browser window */
	if (in_class->fBrowserWindow != slim_nil) {
		self->fNext = in_class->fBrowserWindow->fNext;
		in_class->fBrowserWindow->fNext = self;
	} else {
		self->fNext = self;
		in_class->fBrowserWindow = self;
	}

#ifdef SLIM_CONFIG_USE_PLATE
	self->fWindowFlag |= SLIM_BRWIN_FLAG_PLATEMODE;
#endif

	return slim_true;
}

TBrowserWindow *
BrowserWindow_New(TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe,
				  TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window,
				  slim_int in_device_type)
{
	TAWSPane aws_pane;
	TAWSSplitter aws_splitter;
	TBrowserWindow *self;
#ifdef SLIM_CONFIG_USE_PLATE
	slim_bool is_initialized;
#endif

	if (in_browser->fPanes + 1 > in_browser->fBrowserPaneClass.fMaxPanes) {
		TBrowser_PostError(in_browser, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_TOOMANY_PANES, slim_nil, 1);
		return slim_nil;
	}

	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_BROWSER);
	self = slim_memory_alloc(in_class->fObjectSize);
	SLIM_FROM_POP();
	if(!self)
		return slim_nil;

#ifdef SLIM_CONFIG_USE_PLATE
	aws_pane = slim_nil;
	aws_splitter = slim_nil;
	is_initialized = slim_false;

	self->fPlateWindowContext = slim_memory_alloc(sizeof(TPWSContext));
	if (!(self->fPlateWindowContext)){
		goto error_exit;
	}
	is_initialized = TPWSContext_Initialize(self->fPlateWindowContext, in_browser, self);
	if (!is_initialized){
		goto error_exit;
	}
	aws_pane = PWS_NewRootPaneX(in_aws_pane, self, in_device_type);
	if (!aws_pane){
		goto error_exit;
	}
	aws_splitter = PWS_NewSplitter(in_aws_splitter, aws_pane);
	if (!aws_splitter){
		goto error_exit;
	}
#else
	aws_pane = in_aws_pane;
	aws_splitter = in_aws_splitter;
#endif

	if(!TBrowserWindow_Init(self, in_class, in_browser, in_aws_mainframe, aws_splitter, aws_pane,
							in_parent_window, in_device_type))
		goto error_exit;

	if(in_class->fInitProc){
		if(!(*in_class->fInitProc)(self, in_class, in_browser, in_aws_mainframe, aws_splitter, aws_pane,
								   in_parent_window, in_device_type)){
			TBrowserWindow_Tidy(self);
			goto error_exit;
		}
	}

#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	if (in_parent_window != slim_nil) {
		TBrowserWindow_WebStorage_Clone(self, in_parent_window);
		/* Do not care if this function failed */
	}
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */

	return self;

error_exit:

#ifdef SLIM_CONFIG_USE_PLATE
	if (aws_splitter) {
		PWS_DeleteSplitter(aws_splitter);
	}
	if (aws_pane) {
		PWS_DeleteRootPane(aws_pane);
	}
	if (is_initialized) {
		TPWSContext_Finalize(self->fPlateWindowContext);
	}
	if (self->fPlateWindowContext) {
		slim_memory_free(self->fPlateWindowContext);
	}
#endif

	slim_memory_free(self);
	return slim_nil;
}

void
TBrowserWindow_Tidy(TBrowserWindow *self)
{
	TBrowserWindow *delete_after_this = self;

	if (self->fRootPane)
		TBrowserPane_Tidy(self->fRootPane, SLIM_PANE_TIDY_DELETE);

	TBrowser_ZapWindowRelatedCommands(self->fApp, self);

	if(self->fClass->fTidyProc)
		(*self->fClass->fTidyProc)(self);

	TBrowserHistory_Finalize(&self->fHistory);

#ifdef SLIM_CONFIG_DEBUG
	SLIM_ASSERT(TOpaqueList_Length(&self->fDebugURLList) == 0);
	TOpaqueList_Finalize(&self->fDebugURLList);
#endif
	/* remove browser window from chain */
	while (delete_after_this->fNext != self)
		delete_after_this = delete_after_this->fNext;
	if (delete_after_this == self) {
		self->fClass->fBrowserWindow = slim_nil;
	} else {
		self->fClass->fBrowserWindow = delete_after_this->fNext = self->fNext;
	}

	if (self->fStatus)
		TString_Delete(self->fStatus);
	if (self->fDefaultStatus)
		TString_Delete(self->fDefaultStatus);

	TBrowserWindow_ClearLocalParams(self);
	TBrowser_DeleteLocalParamRoot(self->fApp, self->fLocalParamRoot);
}

void
TBrowserWindow_Delete(TBrowserWindow *self)
{
#ifdef SLIM_CONFIG_USE_PLATE
	TAWSPane aws_pane;
	TAWSSplitter aws_splitter;
	TPWSContext *plate_window_context;

	aws_pane = TBrowserPane_AWSPane(self->fRootPane);
	aws_splitter = self->fRootPane->fAWSSplitter;
	plate_window_context = self->fPlateWindowContext;

	TBrowserWindow_Tidy(self);
	slim_memory_free(self);

	if (aws_splitter)
		PWS_DeleteSplitter(aws_splitter);
	if (aws_pane)
		PWS_DeleteRootPane(aws_pane);
	TPWSContext_Finalize(plate_window_context);
	slim_memory_free(plate_window_context);
#else
	TBrowserWindow_Tidy(self);
	slim_memory_free(self);
#endif
}

void
TBrowserWindow_ReadyRePageMake(TBrowserWindow *self)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *root, *pane;
	BrowserPane_NotifyRePageMakeStateProc proc;
	slim_int dir;
	slim_bool started;

	root = pane = TBrowserWindow_RootPane(self);
	SLIM_ASSERT(root != slim_nil);
	proc = root->fClass->fNotifyRePageMakeStateProc;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	dir = SLIM_DOWN;
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		if (dir == SLIM_DOWN) {
			started = TBrowserPane_IsRePageMakeStarted(pane);
			if (started) {
				pane->fPaneFlag &= ~SLIM_PANE_REPAGEMAKE_BYUSER;
				pane->fBackupFocusedTarget = slim_pix_nil;
				if (proc != slim_nil) {
					(*proc)(pane, SLIM_PANE_REPAGEMAKE_STATE_ABORTED);
				}
				break;
			}
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}

	pane = TBrowserWindow_FocusedPane(self);
	if (pane == slim_nil)
		pane = TBrowserWindow_RootPane(self);

	if (TBrowserPane_IsStarted(pane)) {
		pane->fPaneFlag |= SLIM_PANE_REPAGEMAKE_BYUSER;
		if (proc != slim_nil) {
			(*proc)(pane, SLIM_PANE_REPAGEMAKE_STATE_START);
		}
	}
}

TBrowserPane *
TBrowserWindow_FindNamedPane(TBrowserWindow *self, TBrowserPane *in_from_here, TFixedString in_name)
{
	slim_int dir;
	TBrowserPane *base, *top, *parent, *pane;
	TBrowserPaneTraverse trav;
	slim_bool found;
	TBrowserWindow *window;

	base = in_from_here;
	while ((base->fPaneFlag & (SLIM_PANE_FRAMESET_NEST|SLIM_PANE_PSEUDO_PLACEHOLDER)) != SLIM_FLAG_NONE) {
		base = base->fParent;
		SLIM_ASSERT(base != slim_nil);
		if (base == slim_nil) {
			base = in_from_here;
			break;
		}
	}

	/* target name is not specified , self */
	if (in_name == slim_nil || TFixedString_Length(in_name) == 0)
		return base;

	/* find target pane */
	top = self->fRootPane;

	/* find inner top-most frameset root */
	pane = base->fParent;
	parent = top;  /* if no match */
	while (pane) {
		if (pane->fPaneFlag & SLIM_PANE_FRAMESET_ROOT) {
			parent = pane;
			break;
		}
		pane = pane->fParent;
	}

	/* <BASE target="...."> is already resolved */
	/* target is not specified, target is self */
	found = slim_true;
	/* spacial case _self, _top, _parent, _blank (case sensitive)*/
	if (TFixedString_EqualSS(in_name, SLIM_T("_self"), 5)) {
		/* self, skip */
		return base;
	} else if (TFixedString_EqualSS(in_name, SLIM_T("_top"), 4)) {
		return top;
	} else if (TFixedString_EqualSS(in_name, SLIM_T("_parent"), 7)) {
		return parent;
	} else if (TFixedString_EqualSS(in_name, SLIM_T("_blank"), 6)) {
#ifndef STB_PATCHES_149
		/* always new window */
		found = slim_false;
#else
		/* Avoid to create a new window on Linuxdfb */
		return parent;
#endif /* !STB_PATCHES_149 */
	} else {
		/* first, find from parent (skip parent itself) */
		TFixedString name;
		found = slim_false;
		TBrowserPaneTraverse_Initialize(&trav, parent, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, parent, SLIM_UP))
				break;
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			/* skip parent itself */
			name = pane->fNameStr;
			if ((dir == SLIM_DOWN) && (pane != parent) && name &&	(TFixedString_EqualFS(name, in_name))) {
				if (TBrowserPane_IsAllowedToNavigateTo(in_from_here, pane, slim_true)) {
					return pane;
				}
			}
		}
		if (!found) {
			/* second, find from top of all windows */
			window = self;
			do {
				top = window->fRootPane;
				TBrowserPaneTraverse_Initialize(&trav, top, SLIM_DOWN);
				while (!TBrowserPaneTraverse_Visited(&trav, top, SLIM_UP)) {
					TBrowserPaneTraverse_Next(&trav, &pane, &dir);
					name = pane->fNameStr;
					if ((dir == SLIM_DOWN) && name && (TFixedString_EqualFS(name, in_name))) {
						if (TBrowserPane_IsAllowedToNavigateTo(in_from_here, pane, slim_true)) {
							return pane;
						}
					}
				}
				window = window->fNext;
			} while (!found && window != self);
		}
	}

	/* unknown target, need a new window */
	return slim_nil;
}

static slim_pix
SelectImageMode_FindValidImage(TPageDepot *in_depot, slim_pix in_cur_pix, slim_int in_dir, slim_int in_dx, slim_int in_dy, slim_bool *out_viewable, TRect *out_rect)
{
	slim_pix pix, found_pix = slim_pix_nil;
	TPageFocusTarget *target;
	TPageEmbed *page_embed;
	TRect doc_r;
	slim_bool valid, viewable = slim_false;

	if(in_dir == SLIM_EVT_PREV){
		if(in_cur_pix)
			pix = TPageDepot_PrevItem(in_depot, in_cur_pix);
		else
			pix = TPageDepot_LastChild(in_depot, in_depot->fImageEntryList);
	}else{
		if(in_cur_pix)
			pix = TPageDepot_NextItem(in_depot, in_cur_pix);
		else
			pix = TPageDepot_FirstChild(in_depot, in_depot->fImageEntryList);
	}
	TRect_SetXYWH(&doc_r, 0, 0, in_depot->fPane->fPageLayout.fDocumentWidth,
		in_depot->fPane->fPageLayout.fDocumentHeight);
	while(pix){
		target = TPageDepot_LockItem(in_depot, pix);
		valid = viewable = slim_false;
		if (TPageDepot_FocusTargetBoxRect(in_depot, pix, target, out_rect) &&
			TRect_IntersectRect(out_rect, &doc_r, slim_nil)) {
			viewable = TPageDepot_IsFocusTargetVisible(in_depot, target)
				&& TPageEditor_RectIsViewable(TPageDepot_PageEditor(in_depot), out_rect, in_dx, in_dy);
			switch (target->uCommon.fType) {
			case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
				if (target->uImageEntry.fPageImage) {
					valid = TPageDepot_IsValidImage(in_depot,
						TPageDepot_ParentItem(in_depot, target->uImageEntry.fPageImage));
				}
				break;
			case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
				if (target->uNPStreamEntry.fPageEmbed) {
					page_embed = TPageDepot_LockItem(in_depot, target->uNPStreamEntry.fPageEmbed);
					if (page_embed->fNPStreamInclusionPix) {
						valid = TPageDepot_IsValidImage(in_depot, page_embed->fNPStreamInclusionPix);
					}
					TPageDepot_UnlockItem(in_depot, target->uNPStreamEntry.fPageEmbed);
				}
				break;
			default:
				break;
			}
		}
		TPageDepot_UnlockItem(in_depot, pix);
		if (valid && (in_cur_pix || viewable)) {
			found_pix = pix;
			break;
		}
		if(in_dir == SLIM_EVT_PREV)
			pix = TPageDepot_PrevItem(in_depot, pix);
		else
			pix = TPageDepot_NextItem(in_depot, pix);
	}
	*out_viewable = viewable;
	return found_pix;
}

void
TBrowserWindow_FocusMoveInfo(TBrowserWindow *self, TFocusMoveInfo *out_info, slim_pix in_target_pix,
							 slim_int in_dx, slim_int in_dy)
{
	TPageLayout *layout;
	TPageDepot *depot;
	TPageEditor *editor;
	slim_pix cur_pix, next_pix, focus_target_pix;
	slim_bool viewable;
	TRect r;
	TPageFocusTarget *focus_target;

	slim_memset(out_info, 0, sizeof(TFocusMoveInfo));
	out_info->fFocusedEventTarget = in_target_pix;
	if(!self->fFocusedPane)
		return;

	out_info->fFocusedPane = self->fFocusedPane;
	depot = &self->fFocusedPane->fPageDepot;
	if(!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return;
	layout = &self->fFocusedPane->fPageLayout;
	if((layout->fFlag & SLIM_LAYOUT_STARTED) == SLIM_FLAG_NONE)
		return;
	editor = TBrowserPane_PageEditor(self->fFocusedPane);

	focus_target_pix = in_target_pix;
	if(in_target_pix){
		focus_target = TPageDepot_LocateItem(depot, in_target_pix);
		if((focus_target->uCommon.fType != SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET
		    && !TPageEditor_IsSelectImageMode(editor))
		   || (focus_target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET
		       && TPageEditor_IsSelectImageMode(editor)) ){
			focus_target_pix = slim_pix_nil;
		}
		TPageDepot_UnlocateItem(depot, in_target_pix);
	}
			
	if (TPageEditor_IsSelectImageMode(editor)) {
		if (focus_target_pix)
			out_info->fFocusedEventTarget = focus_target_pix;
		else
			out_info->fFocusedEventTarget = depot->fSelectedImageEntry;
	}else{
		if (focus_target_pix)
			out_info->fFocusedEventTarget = focus_target_pix;
		else
			out_info->fFocusedEventTarget = self->fFocusedPane->fFocusedEventTarget;
	}

	if (out_info->fFocusedEventTarget){
		focus_target = TPageDepot_LocateItem(depot, out_info->fFocusedEventTarget);
		out_info->fFocusedTargetViewable = TPageDepot_IsFocusTargetViewable(depot,
			out_info->fFocusedEventTarget, focus_target, in_dx, in_dy, &out_info->fFocusedTargetRect);
		TPageDepot_UnlocateItem(depot, out_info->fFocusedEventTarget);
	}else{
		out_info->fFocusedTargetViewable = slim_false;
	}

	if (TPageEditor_IsSelectImageMode(editor)) {
		next_pix = SelectImageMode_FindValidImage(depot, out_info->fFocusedEventTarget, SLIM_EVT_PREV, in_dx, in_dy, &viewable, &r);
		if (next_pix) {
			out_info->fEventTarget[SLIM_EVT_PREV] = next_pix;
			out_info->fTargetViewable[SLIM_EVT_PREV] = viewable;
			out_info->fTargetRect[SLIM_EVT_PREV] = r;
		}
		
		next_pix = SelectImageMode_FindValidImage(depot, out_info->fFocusedEventTarget, SLIM_EVT_NEXT, in_dx, in_dy, &viewable, &r);
		if (next_pix) {
			out_info->fEventTarget[SLIM_EVT_NEXT] = next_pix;
			out_info->fTargetViewable[SLIM_EVT_NEXT] = viewable;
			out_info->fTargetRect[SLIM_EVT_NEXT] = r;
		}
	}else{
		cur_pix = out_info->fFocusedEventTarget;
		next_pix = TPageDepot_FindNeighborEventTarget(depot, cur_pix, SLIM_EVT_PREV, in_dx, in_dy, &viewable, &r);
		out_info->fEventTarget[SLIM_EVT_PREV] = next_pix;
		out_info->fTargetViewable[SLIM_EVT_PREV] = viewable;
		out_info->fTargetRect[SLIM_EVT_PREV] = r;
		next_pix = TPageDepot_FindNeighborEventTarget(depot, cur_pix, SLIM_EVT_NEXT, in_dx, in_dy, &viewable, &r);
		out_info->fEventTarget[SLIM_EVT_NEXT] = next_pix;
		out_info->fTargetViewable[SLIM_EVT_NEXT] = viewable;
		out_info->fTargetRect[SLIM_EVT_NEXT] = r;
		if (self->fApp->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DUAL_LIST) {
			next_pix = TPageDepot_FindNeighborEventTarget(depot, cur_pix, SLIM_EVT_PREV_ALT, in_dx, in_dy, &viewable, &r);
			out_info->fEventTarget[SLIM_EVT_PREV_ALT] = next_pix;
			out_info->fTargetViewable[SLIM_EVT_PREV_ALT] = viewable;
			out_info->fTargetRect[SLIM_EVT_PREV_ALT] = r;
			next_pix = TPageDepot_FindNeighborEventTarget(depot, cur_pix, SLIM_EVT_NEXT_ALT, in_dx, in_dy, &viewable, &r);
			out_info->fEventTarget[SLIM_EVT_NEXT_ALT] = next_pix;
			out_info->fTargetViewable[SLIM_EVT_NEXT_ALT] = viewable;
			out_info->fTargetRect[SLIM_EVT_NEXT_ALT] = r;
		}
	}
}

void
TBrowserWindow_DefaultAWSNotifyFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_target, TBrowserPane *in_blur_pane, slim_pix in_blur_target)
{
	TPageFocusTarget *target;
	TPageDepot *depot;
	TPageEditor *editor;
	slim_pix page_input_pix;
	TAWSControl focused_control, blur_control;
	TPageInput_Common *page_input;

	if (!in_focus_pane && !in_blur_pane)
		return;
	focused_control = slim_nil;
	if (in_focus_pane && in_focus_pane->fContent && in_focus_target) {
		depot = TBrowserPane_PageDepot(in_focus_pane);
		editor = TBrowserPane_PageEditor(in_focus_pane);
		target = TPageDepot_LocateItem(depot, in_focus_target);
		if(target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET){
			focused_control = TPageEditor_ElementAWSControl(editor,
				target->uEventTarget.fEditorElement, &page_input_pix);
			if (focused_control) {
				page_input = TPageDepot_LocateItem(depot, page_input_pix);
				page_input->fControlFlag |= SLIM_PAGEINPUT_FLAG_PENDING_NTFYFOCUS;
				TPageDepot_UnlocateItem(depot, page_input_pix);
			}
		}
		TPageDepot_UnlocateItem(depot, in_focus_target);
	}
	blur_control = slim_nil;
	if (in_blur_pane && in_blur_pane->fContent && in_blur_target) {
		depot = TBrowserPane_PageDepot(in_blur_pane);
		editor = TBrowserPane_PageEditor(in_blur_pane);
		target = TPageDepot_LocateItem(depot, in_blur_target);
		if(target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET){
			blur_control = TPageEditor_ElementAWSControl(editor,
				target->uEventTarget.fEditorElement, &page_input_pix);
		}
		TPageDepot_UnlocateItem(depot, in_blur_target);
	}
	TBrowserPane_AWSNotifyFocus((in_focus_pane ? in_focus_pane : in_blur_pane),
		self->fAWSWindow, (in_focus_pane ? in_focus_pane->fAWSPane : slim_nil), focused_control,
		self->fAWSWindow, (in_blur_pane ? in_blur_pane->fAWSPane : slim_nil), blur_control);
}

void
TBrowserWindow_AWSNotifyFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_target, TBrowserPane *in_blur_pane, slim_pix in_blur_target)
{
	if(self->fClass->fAWSNotifyFocus)
		(*self->fClass->fAWSNotifyFocus)(self, in_focus_pane, in_focus_target, in_blur_pane, in_blur_target);
	else
		TBrowserWindow_DefaultAWSNotifyFocus(self, in_focus_pane, in_focus_target, in_blur_pane, in_blur_target);
}

void
TBrowserWindow_UpdateFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_pix,
						   TBrowserPane *in_blur_pane, slim_pix in_blur_pix, slim_int in_flag,
						   slim_int in_dx, slim_int in_dy)
{
	TPageDepot *depot;
	TPageInput_Common *input;
	TPageFocusTarget *focustarget;
	TPageEventTarget *event_target;
	TPageEvent event;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Input *input_item;
	TBrowserPane *pane, *pane_next, *view_pane, *sel_pane;
	TRect r;
	slim_int n, focustargettype;
	slim_pix input_pix;
	slim_bool cur_is_imgselmode, next_is_imgselmode;

	if(in_blur_pane)
		cur_is_imgselmode = TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_blur_pane));
	else
		cur_is_imgselmode = slim_false;
	if(in_blur_pix && in_blur_pane){
		depot = TBrowserPane_PageDepot(in_blur_pane);
		focustarget = TPageDepot_LocateItem(depot, in_blur_pix);
		focustargettype = focustarget->uCommon.fType;
		TPageDepot_UnlocateItem(depot, in_blur_pix);
		if((cur_is_imgselmode && focustargettype == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET) ||
		   (!cur_is_imgselmode && focustargettype != SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET)){
			in_blur_pix = slim_pix_nil;
		}
	}

	if(in_focus_pane)
		next_is_imgselmode = TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_focus_pane));
	else
		next_is_imgselmode = slim_false;
	if(in_focus_pix && in_focus_pane){
		depot = TBrowserPane_PageDepot(in_focus_pane);
		focustarget = TPageDepot_LocateItem(depot, in_focus_pix);
		focustargettype = focustarget->uCommon.fType;
		TPageDepot_UnlocateItem(depot, in_focus_pix);
		if((next_is_imgselmode && focustargettype == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET) ||
		   (!next_is_imgselmode && focustargettype != SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET)){
			return;
		}
	}

	/* scroll */
	if(in_focus_pane){
		depot = TBrowserPane_PageDepot(in_focus_pane);

		if (in_flag & SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN) {
			if(in_focus_pix && TPageDepot_FocusTargetPixBoxRect(depot, in_focus_pix, &r)){
				TBrowserPane_ScrollToRect(in_focus_pane, &r);
			}
			if (in_flag & SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL) {
				view_pane = TBrowserWindow_RootPane(self);
				sel_pane = TBrowserWindow_SelectedPane(self);
				if (TBrowserPane_IsDescendantPane(in_focus_pane, sel_pane))
					view_pane = sel_pane;
				TBrowserWindow_ScrollFrameIntoView(self,
					view_pane, in_focus_pane, in_focus_pix, slim_false);
			}
		} else if (in_dy != 0 || in_dx != 0) {
			if (in_flag & SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL) {
				TBrowserWindow_ScrollPanesBy(self, in_focus_pane, in_dx, in_dy);
			} else {
				TBrowserPane_ScrollBy(in_focus_pane, in_dx, in_dy);
			}
		}
	}

	if ((in_blur_pane == in_focus_pane) && in_focus_pix && (in_blur_pix == in_focus_pix)) {
		return;
	}

	if (in_focus_pane){
		pane = in_focus_pane;

		/* count index of focused pane */
		while (pane != in_focus_pane->fBrowserWindow->fRootPane) {
			if (!pane->fParent) {
				break;
			}
			if (!TBrowserPane_IsFrameSet(pane->fParent) || pane == pane->fParent) {
				break;
			}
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

		if(next_is_imgselmode){
			depot = TBrowserPane_PageDepot(in_focus_pane);
			depot->fSelectedImageEntry = in_focus_pix;
		}else{
			if (in_focus_pane->fFocusedEventTarget && in_focus_pane->fFocusedEventTarget != in_focus_pix) {
				if (in_focus_pane->fPageLayout.fTrackingFocusTarget == in_focus_pane->fFocusedEventTarget
					&& !(in_focus_pane->fPageLayout.fFlag & SLIM_LAYOUT_CONTINUE_TRACKING))
					in_focus_pane->fPageLayout.fTrackingFocusTarget = slim_pix_nil;
				in_focus_pane->fLastFocusedEventTarget = in_focus_pane->fFocusedEventTarget;
			}
			in_focus_pane->fFocusedEventTarget = in_focus_pix;
		}
	}

	if (in_focus_pane && in_focus_pix && !next_is_imgselmode){
		/* remember input value before set focus */
		editor = TBrowserPane_PageEditor(in_focus_pane);
		depot = TBrowserPane_PageDepot(in_focus_pane);
		input_pix = slim_pix_nil;
		event_target = TPageDepot_LocateItem(depot, in_focus_pix);
		if (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_CONTROL) {
			element = TPageEditor_LocateItem(editor, event_target->fEditorElement);
			if (element->fBox) {
				inline_item = TPageEditor_LocateItem(editor, element->fBox);
				input_item = TPageEditor_LocateItem(editor, inline_item->fParagraphItem);
				if (input_item->fType->fID == SLIM_EDITOR_TYPEID_INPUT)
					input_pix = input_item->fPageInput;
				TPageEditor_UnlocateItem(editor, inline_item->fParagraphItem);
				TPageEditor_UnlocateItem(editor, element->fBox);
			}
			TPageEditor_UnlocateItem(editor, event_target->fEditorElement);
		}
		TPageDepot_UnlocateItem(depot, in_focus_pix);
		if (input_pix) {
			input = TPageDepot_LockItem(depot, input_pix);
			if (input->fControlType != SLIM_PAGEINPUT_SELECT)
				TPageDepot_RememberInputValue(depot, input_pix);
			TPageDepot_UnlockItem(depot, input_pix);
		}
	}

	if (in_focus_pane && self->fSelectedPane
		&& !TBrowserPane_IsDescendantPane(in_focus_pane, self->fSelectedPane))
		return;

	self->fFocusedPane = in_focus_pane;
	if (in_focus_pane) {
		TBrowserPane_LockUpdate(in_focus_pane); /* Ugh!: for inhibiting pane to be updated */
	}

	if (in_blur_pane && in_blur_pix){
		editor = TBrowserPane_PageEditor(in_blur_pane);
		depot = TBrowserPane_PageDepot(in_blur_pane);
		if(cur_is_imgselmode){
			if(TPageDepot_FocusTargetPixInvalRect(depot, in_blur_pix, &r)){
				TRect_Offset(&r, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
				TBrowserPane_AWSInvalRect(in_blur_pane, &r);
			}
		}else{
			TPageEditor_FireEventAtEventTarget(editor, in_blur_pix, SLIM_PAGEEVENT_TYPEID_BLUR);
			/* no pointing device, on focus -> mouse over, on blur -> mouse out */
			/* mouse out from it to slim_pix_nil */
			if (editor->fClass->fFlag & SLIM_EDITOR_FLAG_NO_POINTING_DEVICE)
				TPageEditor_MouseOutOver(editor, slim_pix_nil, slim_pix_nil, slim_nil);
		}
	}
	if (in_focus_pane && in_focus_pix){
		editor = TBrowserPane_PageEditor(in_focus_pane);
		depot = TBrowserPane_PageDepot(in_focus_pane);
		if(next_is_imgselmode){
			if(TPageDepot_FocusTargetPixInvalRect(depot, in_focus_pix, &r)){
				TRect_Offset(&r, -editor->fPageLayout->fDisplayLeft, -editor->fPageLayout->fDisplayTop);
				TBrowserPane_AWSInvalRect(in_focus_pane, &r);
			}
		}else{
			TPageEditor_FireEventAtEventTarget(editor, in_focus_pix, SLIM_PAGEEVENT_TYPEID_FOCUS);
			/* no pointing device, on focus -> mouse over, on blur -> mouse out */
			/* mouse over on it (element_pix) */
			if (editor->fClass->fFlag & SLIM_EDITOR_FLAG_NO_POINTING_DEVICE) {
				event_target = TPageDepot_LockItem(depot, in_focus_pix);
				TPageEditor_MouseOutOver(editor, event_target->fEditorElement, slim_pix_nil, slim_nil);
				TPageDepot_UnlockItem(depot, in_focus_pix);
			}
		}
	}

	TBrowserWindow_AWSNotifyFocus(self, in_focus_pane, in_focus_pix, in_blur_pane, in_blur_pix);

	/* fire onfocus and onblur event */
    /* onFocus, onBlur handler is linked at Top most editor element (not root) */
	if (in_blur_pane != in_focus_pane) {
		if (in_blur_pane && in_blur_pane->fContent && TBrowserPane_IsStarted(in_blur_pane)) {
			editor = TBrowserPane_PageEditor(in_blur_pane);
			slim_memset(&event, 0, sizeof(TPageEvent));
			event.u.Object.fTarget = TPageEditor_FirstChild(editor, TPageEditor_Root(editor));
			event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_BLUR];
			event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
				TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
		}
		if (in_focus_pane && in_focus_pane->fContent && TBrowserPane_IsStarted(in_focus_pane)) {
			editor = TBrowserPane_PageEditor(in_focus_pane);
			slim_memset(&event, 0, sizeof(TPageEvent));
			event.u.Object.fTarget = TPageEditor_FirstChild(editor, TPageEditor_Root(editor));
			event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_FOCUS];
			event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
				TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
		}
	}

	if (in_focus_pane) {
		TBrowserPane_UnlockUpdate(in_focus_pane);
		TBrowserPane_AWSUpdatePane(in_focus_pane);
	}
}

/* return slim_true if change occurs */
slim_bool
TBrowserWindow_SetFocusX(TBrowserWindow *self, TBrowserPane *in_pane, slim_pix in_pix,
						 slim_int in_dx, slim_int in_dy, slim_int in_flag)
{
	TPageDepot *depot;
	TPageEventTarget *event_target;
	TBrowserPane *cur_pane;
	slim_int mimetype;
	slim_pix cur_pix, input_pix = slim_pix_nil;
	slim_bool change, cur_is_imgselmode;
	TPageEvent event;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Input *input_item;
	TPageInput_Common *page_input;
	TMIMEInfoClass *mimeinfocls;

	if (in_pane->fContent == slim_nil) {
		/* may be frameset but frame is not specified */
		return slim_false;
	}

	cur_pane = self->fFocusedPane;
	if(cur_pane)
		cur_is_imgselmode = TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(cur_pane));
	else
		cur_is_imgselmode = slim_false;
	if(cur_is_imgselmode){
		depot = TBrowserPane_PageDepot(cur_pane);
		cur_pix = depot->fSelectedImageEntry;
	}else{
		cur_pix = cur_pane ? cur_pane->fFocusedEventTarget : slim_pix_nil;
	}

	/* check onChange */
	change = slim_false;
	if (!cur_is_imgselmode && cur_pix){
		depot = &cur_pane->fPageDepot;
		mimetype = TContent_ContentType(in_pane->fContent);
		mimeinfocls = TContent_Class(in_pane->fContent)->fMIMEInfoClass;
		event_target = TPageDepot_LockItem(depot, cur_pix);
		if (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_CONTROL) {
			editor = TBrowserPane_PageEditor(cur_pane);
			element = TPageEditor_LocateItem(editor, event_target->fEditorElement);
			if (element->fBox) {
				inline_item = TPageEditor_LocateItem(editor, element->fBox);
				input_item = TPageEditor_LocateItem(editor, inline_item->fParagraphItem);
				if (input_item->fType->fID == SLIM_EDITOR_TYPEID_INPUT)
					input_pix = input_item->fPageInput;
				TPageEditor_UnlocateItem(editor, inline_item->fParagraphItem);
				TPageEditor_UnlocateItem(editor, element->fBox);
			}
			TPageEditor_UnlocateItem(editor, event_target->fEditorElement);
			if (input_pix) {
				page_input = TPageDepot_LockItem(depot, input_pix);
				if (page_input->fControlType == SLIM_PAGEINPUT_CHECKBOX || page_input->fControlType == SLIM_PAGEINPUT_RADIO) {
					change = slim_false;
				} else if (page_input->fControlType != SLIM_PAGEINPUT_SELECT) {
					if (cur_pane && cur_pane == in_pane &&
					    cur_pane->fFocusedEventTarget == in_pix) {
						change = slim_false;
					}else{
						change = TPageDepot_CheckChangeInputValue(depot, input_pix);
					}
				}else{
					if(MIMEInfo_IDIsWML(mimeinfocls, mimetype) &&
						(in_flag & SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT)){
						change = slim_true;
						TPageDepot_RememberInputValue(depot, input_pix);
					}else{
						change = TPageDepot_CheckChangeInputValue(depot, input_pix);
					}
				}
				TPageDepot_UnlockItem(depot, input_pix);
			}
			/* invoke onChange event and bulr and focus */
			if (change) {
				slim_memset(&event, 0, sizeof(TPageEvent));
				event.u.Object.fTarget = event_target->fEditorElement;
				event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CHANGE];
				event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
				event.u.Change.fFocusFlag = in_flag;
				event.u.Change.fFocusPane = in_pane;
				event.u.Change.fFocusTarget = in_pix;
				event.u.Change.fBlurPane = cur_pane;
				event.u.Change.fBlurTarget = cur_pix;
#ifdef STB_PATCHES_ONCHANGE
				if(!editor->fFiredOnChangeByTextInput){
#endif  /*STB_PATCHES_ONCHANGE*/
				TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);

#ifdef STB_PATCHES_ONCHANGE
					editor->fFiredOnChangeByTextInput=slim_false;
				}
#endif  /*STB_PATCHES_ONCHANGE*/
#ifdef SLIM_CONFIG_USE_WML
				event.u.Object.fTarget = event_target->fEditorElement;
				event.u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_PICK];
				event.u.Object.fCurrentFlag = (event.u.Object.fEventType->fFlag);
#ifdef STB_PATCHES_ONCHANGE
				if(!editor->fFiredOnChangeByTextInput){
#endif  /*STB_PATCHES_ONCHANGE*/
				TPageEditor_FireEventAtElement(editor, event.u.Object.fTarget, &event);
#ifdef STB_PATCHES_ONCHANGE
					editor->fFiredOnChangeByTextInput=slim_false;
				}
#endif  /*STB_PATCHES_ONCHANGE*/
#endif
			}
		}
		TPageDepot_UnlockItem(depot, cur_pix);
	}

#ifdef SLIM_CONFIG_ONCHANGE_IECOMPATIBLE
	if (!change) {
		/* current focus is nil, or no control, or no change, just update focus */
		TBrowserWindow_UpdateFocus(self, in_pane, in_pix, cur_pane, cur_pix, in_flag, in_dx, in_dy);
	}
#else
	TBrowserWindow_UpdateFocus(self, in_pane, in_pix, cur_pane, cur_pix, in_flag, in_dx, in_dy);
	if (change && in_pix && (in_flag & SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT)) {
		depot = TBrowserPane_PageDepot(in_pane);
		editor = TBrowserPane_PageEditor(in_pane);
		event_target = TPageDepot_LockItem(depot, in_pix);
		TPageEditor_ElementAWSControl(editor, event_target->fEditorElement, &input_pix);
		if (input_pix) {
			page_input = TPageDepot_LockItem(depot, input_pix);
			if (!(page_input->fControlFlag & SLIM_PAGEINPUT_FLAG_DISABLED)) {
				TPageEditor_EnterControlEdit(editor,
					event_target->fEditorElement, (in_flag & SLIM_WINDOW_SETFOCUS_FLAG_CLICK));
			}
			TPageDepot_UnlockItem(depot, input_pix);
		} else if (in_flag & SLIM_WINDOW_SETFOCUS_FLAG_CLICK) {
			/* anchor, area */
			/* onclick (cancellable) -> activate */
			slim_memset(&event, 0, sizeof(TPageEvent));
			event.u.Mouse.fX = event.u.Mouse.fY = event.u.Mouse.fTargetX = event.u.Mouse.fTargetY = 0;
			event.u.Mouse.fTarget = event_target->fEditorElement;
			event.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
			event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
			event.u.Mouse.fRelatedTarget = slim_pix_nil;
			event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
			event.u.Mouse.fCurrentFlag = event.u.Object.fEventType->fFlag;
			TPageEditor_FireEventAtElement(editor, event_target->fEditorElement, &event);
		}
		TPageDepot_UnlockItem(depot, in_pix);
	}
#endif
	return change;
}

void
TBrowserWindow_BlurFocus(TBrowserWindow *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TBrowserPane *cur_pane;

	cur_pane = self->fFocusedPane;
	if (cur_pane && cur_pane == in_pane && cur_pane->fFocusedEventTarget == in_pix) {
		/* this entry is focused, so blur it */
		TBrowserWindow_SetFocus(self, in_pane, slim_pix_nil);
	}
}

TBrowserPane *
TBrowserWindow_SearchParentFrame(TBrowserWindow *self, TBrowserPane *in_pane)
{
	TBrowserPane *pane, *parent, *root;

	pane = (in_pane != slim_nil ? in_pane : self->fFocusedPane);
	root = self->fRootPane;
	if (!pane || pane == root)
		return slim_nil;
	for (;;) {
		parent = pane->fParent;
		if (!parent || parent == pane)
			return slim_nil;
		if (!TBrowserPane_IsFrameSet(parent)) {
			return parent;
		}
		if (parent == root)
			return slim_nil;
		pane = parent;
	}
}

slim_bool
TBrowserWindow_ParentFrame(TBrowserWindow *self)
{
	TBrowserPane *parent_pane, *sel_pane;

	parent_pane = TBrowserWindow_SearchParentFrame(self, slim_nil);
	if (!parent_pane)
		return slim_false;

	sel_pane = TBrowserWindow_SelectedPane(self);
	if (sel_pane != slim_nil && !TBrowserPane_IsDescendantPane(parent_pane, sel_pane))
		TBrowserWindow_SelectPane(self, slim_nil);
	TBrowserWindow_SetFocus(self, parent_pane, parent_pane->fFocusedEventTarget);
	return slim_true;
}

TBrowserPane *
TBrowserWindow_SearchNextFrame(TBrowserWindow *self, TBrowserPane *in_pane, slim_bool in_ignore_iframe)
{
	TBrowserPane *root_pane, *start_pane, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool found;

	start_pane = (in_pane != slim_nil ? in_pane : self->fFocusedPane);
	root_pane = in_ignore_iframe ? TBrowserWindow_RootIFrame(self, start_pane) : TBrowserWindow_RootPane(self);
	if (start_pane == slim_nil)
		start_pane = root_pane;
	TBrowserPaneTraverse_Initialize(&trav, start_pane, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	found = slim_false;
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_DOWN) {
			if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT)) {
			    TBrowserPaneTraverse_SkipDescendants(&trav); 
			} else {
				if (TBrowserPane_IsSelectablePane(pane)) {
					found = slim_true;
					break;
				}
			}
		}
	}
	if (!found && start_pane != root_pane) {
		TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, start_pane, SLIM_DOWN))
				break;
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			if (dir == SLIM_DOWN) {
				if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) && (pane != root_pane)) {
				    TBrowserPaneTraverse_SkipDescendants(&trav); 
				} else {
					if (TBrowserPane_IsSelectablePane(pane)) {
						found = slim_true;
						break;
					}
				}
			}
		}
	}
	if (found)
		return pane;
	else
		return slim_nil;
}

slim_bool
TBrowserWindow_HasNextFrameX(TBrowserWindow *self, slim_bool in_ignore_iframe)
{
	TBrowserPane *next_pane;

	next_pane = TBrowserWindow_SearchNextFrame(self, slim_nil, in_ignore_iframe);
	if (next_pane)
		return slim_true;
	else
		return slim_false;
}

void
TBrowserWindow_NextFrameX(TBrowserWindow *self, slim_bool in_ignore_iframe)
{
	TBrowserPane *next_pane, *sel_pane;

	next_pane = TBrowserWindow_SearchNextFrame(self, slim_nil, in_ignore_iframe);
	if (next_pane) {
		sel_pane = TBrowserWindow_SelectedPane(self);
		if (sel_pane != slim_nil && !TBrowserPane_IsDescendantPane(next_pane, sel_pane))
			TBrowserWindow_SelectPane(self, slim_nil);
		TBrowserWindow_SetFocus(self, next_pane, next_pane->fFocusedEventTarget);
	}
}

TBrowserPane *
TBrowserWindow_SearchPrevFrame(TBrowserWindow *self, TBrowserPane *in_pane, slim_bool in_ignore_iframe)
{
	TBrowserPane *root_pane, *start_pane, *prev_pane, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;

	start_pane = (in_pane != slim_nil ? in_pane : self->fFocusedPane);
	root_pane = in_ignore_iframe ? TBrowserWindow_RootIFrame(self, start_pane) : TBrowserWindow_RootPane(self);
	if (start_pane == slim_nil)
		start_pane = root_pane;
	TBrowserPaneTraverse_Initialize(&trav, start_pane, SLIM_DOWN);
	prev_pane = start_pane;
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root_pane, SLIM_UP))
			break;
		if (dir == SLIM_DOWN) {
			if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT))
			    TBrowserPaneTraverse_SkipDescendants(&trav); 
			else if (TBrowserPane_IsSelectablePane(pane))
				prev_pane = pane;
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	if (start_pane != root_pane) {
		pane = root_pane;
		dir = SLIM_DOWN;
		TBrowserPaneTraverse_Initialize(&trav, root_pane, SLIM_DOWN);
		for (;;) {
			if (TBrowserPaneTraverse_Visited(&trav, start_pane, SLIM_DOWN))
				break;
			if (dir == SLIM_DOWN) {
				if (in_ignore_iframe && (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) && (pane != root_pane))
				    TBrowserPaneTraverse_SkipDescendants(&trav); 
				else if (TBrowserPane_IsSelectablePane(pane))
					prev_pane = pane;
			}
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		}
	}

	return (prev_pane != start_pane ? prev_pane : slim_nil);
}

void
TBrowserWindow_PrevFrameX(TBrowserWindow *self, slim_bool in_ignore_iframe)
{
	TBrowserPane *prev_pane, *sel_pane;

	prev_pane = TBrowserWindow_SearchPrevFrame(self, slim_nil, in_ignore_iframe);
	if (prev_pane) {
		sel_pane = TBrowserWindow_SelectedPane(self);
		if (sel_pane != slim_nil && !TBrowserPane_IsDescendantPane(prev_pane, sel_pane))
			TBrowserWindow_SelectPane(self, slim_nil);
		TBrowserWindow_SetFocus(self, prev_pane, prev_pane->fFocusedEventTarget);
	}
}

slim_bool
TBrowserWindow_ScrollFrameIntoView(TBrowserWindow *self, TBrowserPane *in_view_pane,
								   TBrowserPane *in_target_pane, slim_pix in_target_pix,
								   slim_bool in_scroll_target_pane)
{
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageLayout *layout;
	TRect r, rr;
	slim_int dx, dy;
	slim_bool scrolled, use_rect = slim_false;

	if (in_target_pane == slim_nil)
		in_target_pane = self->fFocusedPane;
	if (in_target_pane == slim_nil)
		return slim_false;
	scrolled = slim_false;
	if (in_target_pix
		&& TBrowserPane_IsStarted(in_target_pane)
		&& !(in_target_pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)) {
		depot = TBrowserPane_PageDepot(in_target_pane);
		if (in_scroll_target_pane) {
			if (TPageDepot_FocusTargetPixBoxRect(depot, in_target_pix, &r))
				scrolled = TBrowserPane_ScrollToRect(in_target_pane, &r);
			if (TPageDepot_FocusTargetPixBoxRect(depot, in_target_pix, &r))
				use_rect = slim_true;
		} else {
			if (TPageDepot_FocusTargetPixBoxRect(depot, in_target_pix, &r)) {
				layout = &in_target_pane->fPageLayout;
				TPageLayout_ContentRect(layout, &rr);
				TRect_Offset(&rr, layout->fDisplayLeft, layout->fDisplayTop);
				if (TRect_IntersectRect(&r, &rr, &r))
					use_rect = slim_true;
			}
		}
	}

	pane = in_target_pane;
	while (pane != in_view_pane && pane->fParent) {
		pane = pane->fParent;
		if (use_rect)
			TBrowserPane_ScrollAmountIntoView(pane, in_target_pane, &r, &dx, &dy);
		else
			TBrowserPane_ScrollAmountIntoView(pane, in_target_pane, slim_nil, &dx, &dy);
		if (dx != 0 || dy != 0) {
			if (TBrowserPane_ScrollBy(pane, dx, dy))
				scrolled = slim_true;
		}
	}
	return scrolled;
}

slim_bool
TBrowserWindow_ScrollPanesBy(TBrowserWindow *self, TBrowserPane *in_pane,
							 slim_int in_dx, slim_int in_dy)
{
	TBrowserPane *pane, *sel_pane;
	TPageLayout *layout;
	TRect r, vr;
	slim_int total_dx, total_dy, dx, dy, left, top;
	slim_bool scrolled;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	TRect_SetXYWH(&r, 0, 0, 0, 0);
#endif

	SLIM_UNINITIALIZE(TRect_SetXYWH(&r, 0, 0, 0, 0));

	sel_pane = TBrowserWindow_SelectedPane(self);
	scrolled = slim_false;
	total_dx = in_dx;
	total_dy = in_dy;
	pane = in_pane;
	for (;;) {
		if (pane->fPaneFlag & SLIM_PANE_WAITING_REUSE)
			break;
		layout = &pane->fPageLayout;
		TPageLayout_ContentRect(layout, &vr);
		if (pane == in_pane) {
			TRect_SetRect(&r, &vr);
			dx = total_dx;
			dy = total_dy;
		} else {
			if (total_dx > 0) {
				dx = (r.fX + r.fWidth) - (vr.fX + vr.fWidth);
				dx = SLIM_MIN(SLIM_MAX(dx, 0), total_dx);
			} else if (total_dx < 0) {
				dx = r.fX - vr.fX;
				dx = SLIM_MAX(SLIM_MIN(dx, 0), total_dx);
			} else {
				dx = 0;
			}
			if (total_dy > 0) {
				dy = (r.fY + r.fHeight) - (vr.fY + vr.fHeight);
				dy = SLIM_MIN(SLIM_MAX(dy, 0), total_dy);
			} else if (total_dy < 0) {
				dy = r.fY - vr.fY;
				dy = SLIM_MAX(SLIM_MIN(dy, 0), total_dy);
			} else {
				dy = 0;
			}
		}
		if (!TBrowserPane_IsFrameSet(pane)) {
			TPageLayout_CalcScrolledPosition(layout, dx, dy, &left, &top);
			dx = left - layout->fDisplayLeft;
			dy = top - layout->fDisplayTop;
			if (TBrowserPane_ScrollBy(pane, dx, dy)) {
				scrolled = slim_true;
				total_dx -= dx;
				total_dy -= dy;
				if (pane != in_pane) {
					r.fX -= dx;
					r.fY -= dy;
				}
			}
		}
		if (pane->fParent == slim_nil || pane == sel_pane || (total_dy == 0 && total_dx == 0))
			return scrolled;
		if (!TBrowserPane_TransCoordToParentPane(pane, &r))
			break;
		pane = pane->fParent;
	}
	return scrolled;
}

slim_bool
TBrowserWindow_SelectPane(TBrowserWindow *self, TBrowserPane *in_pane)
{
	TBrowserPane *pane;

	if (self->fSelectedPane == self->fRootPane) {
		SLIM_ASSERT(self->fSelectedPane != self->fRootPane);
		self->fSelectedPane = slim_nil;
	}
	if (in_pane) {
		if (self->fSelectedPane) {
			return slim_false;
		}
		if (!TBrowserPane_IsSelectablePane(in_pane)) {
			return slim_false;
		}
		if (in_pane == self->fRootPane) {
			return slim_false;
		}
		pane = self->fSelectedPane;
		self->fSelectedPane = in_pane;
		if (!TBrowserPane_AWSSelectPane(in_pane, slim_true)){
			self->fSelectedPane = pane;
			return slim_false;
		}
		self->fPendingSelectedPane = slim_nil;	/* user's selection -> cancel automatic re-selection */
		if (in_pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
			TBrowserPane_MarkIFrameDeselecting(in_pane, slim_false);
		}
	} else {
		pane = self->fSelectedPane;
		if (pane == slim_nil) {
			return slim_false;
		}
		if (pane->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
			TBrowserPane_MarkIFrameDeselecting(pane, slim_true);
		}
		self->fSelectedPane = slim_nil;
		if (!TBrowserPane_AWSSelectPane(pane, slim_false)) {
			return slim_false;
		}
	}
	return slim_true;
}

void
TBrowserWindow_NotifyActionEvent(TBrowserWindow *self, TAWSEvent *in_event)
{
	if (self->fFocusedPane == slim_nil)/* Ugh!: // || self->fFocusedPane->fFocusedEventTarget == slim_pix_nil) */
		return;
	TBrowserPane_NotifyUIEvent(self->fFocusedPane, in_event);
}

void
TBrowserWindow_StartTextSelection(TBrowserWindow *self, TBrowserPane *in_pane)
{
	if (self->fTextSelectionPane && self->fTextSelectionPane != in_pane)
		TPageEditor_SelectNone(&self->fTextSelectionPane->fPageLayout.fPageEditor, slim_true);
	self->fTextSelectionPane = in_pane;
	TPageEditor_SelectNone(&self->fTextSelectionPane->fPageLayout.fPageEditor, slim_true);
}

void
TBrowserWindowProgressInfo_Initialize(TBrowserWindowProgressInfo *self)
{
	slim_memset(self, 0, sizeof(*self));
	self->fDoneFlag = SLIM_BRWINPROGINFO_PAGE_DONE;
	self->fPercent = 100;
}

void
TBrowserWindowProgressInfo_CalcContentSpec(TBrowserWindowProgressInfo *self, TContentSpec in_spec)
{
	slim_int content_length, current_length;

	if (TContentSpec_IsVisited(in_spec))
		return;	/* already calculated spec */
	TContentSpec_SetVisited(in_spec, slim_true);
	self->fTotalRequestLength += TContentSpec_RequestLen(in_spec);
	self->fTotalRequestSent += TContentSpec_RequestSent(in_spec);
	content_length = TContentSpec_ContentLength(in_spec);
	current_length = TContentSpec_CurrentLength(in_spec);
	if (content_length >= 0) {
		self->fContents++;
		self->fTotalCurrentLength += current_length;
		self->fTotalContentLength += content_length;
	} else {
		self->fUnknownContents++;
		SLIM_ASSERT(current_length >= 0);
		self->fUnknownCurrentLength += current_length;
	}
}

void
TBrowserWindow_CalcProgressInfo(TBrowserWindow *self, TBrowserWindowProgressInfo *inout_info)
{
	TBrowserPane *pane, *root = self->fRootPane;
	TBrowserPaneTraverse trav;
	slim_int dir, total_pane, remain, div = 1;

	total_pane = 0;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		if (dir == SLIM_DOWN && !(pane->fPaneFlag & SLIM_PANE_FRAMESET_NEST)) {
			total_pane++;
			if (pane->fNextContent) {
				/* fNextContent exists */
				/* clear all flag, because content is not done */
				inout_info->fDoneFlag &= ~SLIM_BRWINPROGINFO_PAGE_DONE;
				/* next content is treated as length "0" */
				if (!(pane->fPaneFlag & SLIM_PANE_PSEUDO_PLACEHOLDER)) {
					TBrowserWindowProgressInfo_CalcContentSpec(inout_info, TContent_ContentSpec(pane->fNextContent));
				}
			} else if (pane->fContent) {
				/* fNextContent does not exists and fContent exists */
				if (TContent_CheckDone(pane->fContent)) {
					/* if the content is done then, check pagameke and inclusion */
					if (!(pane->fPaneFlag & SLIM_PANE_PAGEMAKER_DONE)) {
						inout_info->fDoneFlag &= ~SLIM_BRWINPROGINFO_PAGEMAKE_DONE;
					}
				} else {
					/* clear all flag because content is not done */
					inout_info->fDoneFlag &= ~SLIM_BRWINPROGINFO_CONTENT_DONE;
				}
				if (!(pane->fPaneFlag & SLIM_PANE_PSEUDO_PLACEHOLDER)) {
					TBrowserWindowProgressInfo_CalcContentSpec(inout_info, TContent_ContentSpec(pane->fContent));
				}
				TPageDepot_CalcProgressInfo(&pane->fPageDepot, inout_info);
			} else {
				/* fContent and fNextContent is nil, special case, treat as page is done */
			}
		}
	}
	TContentSpecList_ClearVisited(&self->fApp->fContentClass.fContentSpecList);

	if(total_pane == 0)
		return;

	if (inout_info->fContents == 0 ||
	    inout_info->fTotalContentLength == 0){
		if(inout_info->fUnknownCurrentLength > 0 ||
		   inout_info->fTotalCurrentLength > 0){
			inout_info->fPercent = 1;
		}else{
			inout_info->fPercent = 0;
		}
		return;
	}
	remain = inout_info->fTotalContentLength / 100;
	while (remain / 10 != 0) {
		div *= 10;
		remain /= 10;
	}
	inout_info->fPercent = inout_info->fTotalCurrentLength / div * inout_info->fContents * 99 /
		(inout_info->fTotalContentLength /div * (inout_info->fContents + inout_info->fUnknownContents));
	if(inout_info->fPercent > 99)
		inout_info->fPercent = 99;
}

void
TBrowserWindow_IncrDecrDocProgressCount(TBrowserWindow *self, slim_int in_n,
	TBrowserPane *in_pane, TContent in_content, slim_int in_flag)
{
	slim_int err;
	slim_bool is_incl, is_next;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	TPageEditor * editor = slim_nil; /* beirong_nds */
#endif
	SLIM_ASSERT(in_n != 0);

	is_incl = (in_flag & SLIM_WINDOW_INCDECDOCPROG_INCLUSION);
	is_next = (in_flag & SLIM_WINDOW_INCDECDOCPROG_NEXTCONTENT);
	if (in_n > 0){
		if (self->fDocumentProgressCount == 0){
			SLIM_DP(("Document Start"));
			SLIM_LOG_SIGNAL(DOCSTART);

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
			Log_DocStart();
#endif
			
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE 
			if (self->fApp->fEnableDrawAtOnce)			
				self->fCheckAutoFocusRect = slim_false;
			self->fWinState = SLIM_BROWSER_WINSTATE_DOCSTART;

            /* beirong_nds */
			editor = TBrowserPane_PageEditor(self->fRootPane);	
			editor->fImageDocodeDone = slim_false;
            /* end beirong_nds */
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
			if(in_flag!=SLIM_WINDOW_INCDECDOCPROG_INCLUSION) {
#ifdef STB_PATCHES_APA_DISPATCH_FIX
				if(!editor->fPageDepot->fApaCalledSetLocation){
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
					TBrowser_PostWindowState(self->fApp, self, SLIM_BROWSER_WINSTATE_DOCSTARTLOAD);
					self->fLoading=slim_true;
#ifdef STB_PATCHES_APA_DISPATCH_FIX
				}
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
			}
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
			TBrowser_PostWindowState(self->fApp, self, SLIM_BROWSER_WINSTATE_DOCSTART);
			TBrowserWindowProgressInfo_Initialize(&self->fProgressInfo);
			self->fProgressInfo.fDoneFlag = SLIM_FLAG_NONE;
			self->fProgressInfo.fPercent = 0;
			TBrowser_PostWindowProgressInfo(self->fApp, self);
#ifdef STB_PATCHES_240
			self->fDrawCounter = 0;
			self->fWindowFlag |= SLIM_BRWIN_FLAG_REDUCE_DRAW;
#endif /* STB_PATCHES_240 */
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_LOOM
			JS_SetGCPrefsOnProg(&self->fApp->fJavaScriptCoreClass, self->fApp->fPref.fJSGCHeartBeatPeriod, self->fApp->fPref.fJSGCHeadroom);
#else
			JS_SetGCDelayPeriodOnProg(&self->fApp->fJavaScriptCoreClass, self->fApp->fPref.fJSGCDelayPeriodOnProg);		
#endif
#endif
		}
		self->fDocumentProgressCount += in_n;
		/* check content reading form net */
		if (in_content) {
			if(TContent_IsUseNet(in_content) && !TContent_IsReadFromCache(in_content)
			   && !TContent_CheckDone(in_content)){
				TContent_SetInstanceFlag(in_content, SLIM_CONTENTINSTANCE_FLAG_READFROMNET);
			}
			if (TContent_InstanceFlag(in_content) & SLIM_CONTENTINSTANCE_FLAG_READFROMNET){
				if ((self->fDocumentReadingCount == 0) && !(self->fWindowFlag & SLIM_BRWIN_FLAG_NOTIFY_DOCNETREAD)) {
					self->fWindowFlag |= SLIM_BRWIN_FLAG_NOTIFY_DOCNETREAD;
					TBrowser_PostWindowState(self->fApp, self, SLIM_BROWSER_WINSTATE_DOCNETREAD);
				}
				self->fDocumentReadingCount += in_n;
			}
		}
	}else{
		self->fDocumentProgressCount += in_n;
		/* check content status code, content length and error */
		if (in_content) {
			err = TContent_ErrorCode(in_content);
			if ((err != SLIM_E_OK) &&
			    (!is_incl || self->fApp->fPref.fNotifyInclError) &&
			    !(in_flag & SLIM_WINDOW_INCDECDOCPROG_NO_CONTERR)){
				TBrowser_PostContentError(self->fApp, in_pane, err, TContent_StatusCode(in_content),
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
					TContent_URL(in_content), TContent_By(in_content), is_incl, is_next,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
					TContent_URL(in_content), TContent_By(in_content), is_incl, is_next);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
			}
			if (!is_incl)
				TBrowser_PostPaneState(self->fApp, in_pane, SLIM_BROWSER_PANESTATE_DOCDONE);
			if (TContent_InstanceFlag(in_content) & SLIM_CONTENTINSTANCE_FLAG_READFROMNET){
				self->fDocumentReadingCount += in_n;
				SLIM_ASSERT(self->fDocumentReadingCount>=0);
				TContent_ClearInstanceFlag(in_content, SLIM_CONTENTINSTANCE_FLAG_READFROMNET);
			}
		}
		if (self->fDocumentProgressCount == 0){
			SLIM_DP(("Document Done"));
			SLIM_LOG_SIGNAL(DOCDONE);

#ifndef ASE_SLIM_CONFIG_USE_DRAWATONCE /*when draw at once is enabled we end logging when we end decoding all images and posting flag SLIM_BROWSER_WINSTATE_DOCDONELOAD*/
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
			{
				TURLString url;
				TContent cont = TBrowserWindow_RootPane(self)->fContent;
				slim_char *url_str;
				slim_int url_len;
				url = cont ? TContent_URL(cont) : slim_nil;
				if (url) {
					url_len = TURLString_Length(url);
					url_str = TURLString_Lock(url);
					Log_DocDone(url_str, url_len);
					TURLString_Unlock(url);
				} else {
					Log_DocDone(SLIM_T("(Unknown URL)"), 12);
				}
			}
#endif
#endif /*ASE_SLIM_CONFIG_USE_DRAWATONCE*/
			self->fWindowFlag &= ~SLIM_BRWIN_FLAG_NOTIFY_DOCNETREAD;
			if(self->fProgressInfo.fPercent < 100 ||
			   self->fProgressInfo.fDoneFlag != SLIM_BRWINPROGINFO_PAGE_DONE){
				TBrowserWindowProgressInfo_Initialize(&self->fProgressInfo);
				(*self->fClass->fCalcProgressInfo)(self, &self->fProgressInfo);
				self->fProgressInfo.fDoneFlag = SLIM_BRWINPROGINFO_PAGE_DONE;
				self->fProgressInfo.fPercent = 100;
				
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE 
				if (self->fApp->fEnableDrawAtOnce)
				{
					self->fCheckAutoFocusRect = slim_false;
				}
				self->fWinState = SLIM_BROWSER_WINSTATE_DOCDONE;
#endif

				TBrowser_PostWindowProgressInfo(self->fApp, self);
			}  
#ifndef ASE_SLIM_CONFIG_USE_DRAWATONCE /*better to post it in the same time as the images are decoded*/                                                             
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
#ifdef STB_PATCHES_APA_DISPATCH_FIX
			if(!editor->fPageDepot->fApaCalledSetLocation){
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
				if(self->fLoading){
					TBrowser_PostWindowState(self->fApp, self, SLIM_BROWSER_WINSTATE_DOCDONELOAD);
					self->fLoading =slim_false;	
				}
#ifdef STB_PATCHES_APA_DISPATCH_FIX
			}
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
#endif /*ASE_SLIM_CONFIG_USE_DRAWATONCE*/
			TBrowser_PostWindowState(self->fApp, self, SLIM_BROWSER_WINSTATE_DOCDONE);
			SLIM_ASSERT(self->fDocumentReadingCount==0);
			self->fDocumentReadingCount = 0;
#ifdef STB_PATCHES_240
			self->fDrawCounter = 0;
			self->fWindowFlag &= ~SLIM_BRWIN_FLAG_REDUCE_DRAW;
#endif /* STB_PATCHES_240 */
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
			self->fWindowFlag &= ~SLIM_BRWIN_FLAG_REWIND;
			in_pane->fRewindFlag &= ~SLIM_PANE_REWIND;
			if (self->fWindowFlag & SLIM_BRWIN_FLAG_NEED_REDRAW){
				TPageEditor_Draw(&in_pane->fPageLayout.fPageEditor, slim_nil);
			}
#endif
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
			TMultiTableHash_DebugDumpDistribution(&self->fApp->fJavaScriptCoreClass.fHash);
#endif
#ifdef SLIM_CONFIG_LOOM
			JS_SetGCPrefsByDefault(&self->fApp->fJavaScriptCoreClass);
#else
			JS_SetGCDelayPeriodByDefault(&self->fApp->fJavaScriptCoreClass);
#endif
#endif
		}
	}
	SLIM_ASSERT(self->fDocumentProgressCount >= 0);
}

slim_bool
TBrowserWindow_CheckTotalSize(TBrowserWindow *self)
{
	slim_bool ok, check_limit, post_info;
	TBrowserWindowProgressInfo info;

	post_info = (self->fApp->fBrowserFlag & SLIM_BROWSER_FLAG_NOTIFY_WINDOWPROGRESSINFO);
	check_limit = (self->fTotalContentSizeLimit >= 0 && self->fDocumentReadingCount > 0);

	if(!post_info && !check_limit)
		return slim_true;

	TBrowserWindowProgressInfo_Initialize(&info);
	(*self->fClass->fCalcProgressInfo)(self, &info);

	if (check_limit) {
		/* check total content size limit */
		if ((info.fTotalCurrentLength + info.fUnknownCurrentLength) > self->fTotalContentSizeLimit &&
		    !(self->fRootPane->fPaneFlag & SLIM_PANE_ABORT_CONTENT)){
			ok = TBrowser_PostError(self->fApp, SLIM_BROWSER_ERROR_TYPE_WINDOW, self,
				SLIM_BROWSER_ERROR_TOTAL_SIZEOVER, slim_nil, 0);
			TBrowserWindow_Abort(self, SLIM_PANE_ABORT_CONTENT);
			if(!ok){
				return slim_false;
			}
			TBrowserWindowProgressInfo_Initialize(&info);
			(*self->fClass->fCalcProgressInfo)(self, &info);
		}
	}

	if(self->fProgressInfo.fPercent == info.fPercent &&
	   self->fProgressInfo.fContents == info.fContents){
		post_info = slim_false;
	}

	self->fProgressInfo = info;

	if(post_info){
		ok = TBrowser_PostWindowProgressInfo(self->fApp, self);
		if(!ok){
			return slim_false;
		}
	}
	return slim_true;
}

void
TBrowserWindow_SetMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom)
{
	if (in_denom * in_numer <= 0)
		return;
	if (in_numer == in_denom){
		self->fWindowPref.fMag = SLIM_FIXED_POINT(1, 1);
		self->fWindowPref.fFlag &= ~SLIM_PAGEPREF_FLAG_MAG;
	}else{
		self->fWindowPref.fMag = SLIM_FIXED_POINT(in_numer, in_denom);
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_MAG;
	}
}

void
TBrowserWindow_SetTextMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom)
{
	if (in_denom * in_numer <= 0)
		return;
	if (in_numer == in_denom){
		self->fWindowPref.fTextMag = SLIM_FIXED_POINT(1, 1);
		self->fWindowPref.fFlag &= ~SLIM_PAGEPREF_FLAG_TEXTMAG;
	}else{
		self->fWindowPref.fTextMag = SLIM_FIXED_POINT(in_numer, in_denom);
		self->fWindowPref.fFlag |= SLIM_PAGEPREF_FLAG_TEXTMAG;
	}
}

void
TBrowserWindow_SetImageMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom)
{
	if (in_denom * in_numer <= 0)
		return;
	self->fWindowPref.fImageMag = SLIM_FIXED_POINT(in_numer, in_denom);
}

void
TBrowserWindow_SetDrawMag(TBrowserWindow *self, slim_int in_numer, slim_int in_denom)
{
	if ((in_denom * in_numer) <= 0 || in_denom <= 0 || in_numer <= 0) {
		return;
	}

#ifdef SLIM_CONFIG_USE_PLATE
	TPWSContext_SetDrawMag(self->fPlateWindowContext, in_numer, in_denom);
#else
	SLIM_ASSERT(slim_false);
#endif
}

void
TBrowserWindow_SetCSSMediaTypes(TBrowserWindow *self, slim_int in_media_types)
{
	self->fWindowPref.fMediaTypes = in_media_types;
	self->fWindowPref.fMediaGroups =
		CSSParser_MediaGroups(&self->fApp->fPageDepotClass.fCSSParserClass, in_media_types);
}

void
TBrowserWindow_SetMobileLinkDiscovery(TBrowserWindow *self, slim_bool in_enable)
{
	if (in_enable)
		self->fWindowPref.fAltLinkMedia = SLIM_CSS_MT_HANDHELD;
	else
		self->fWindowPref.fAltLinkMedia = SLIM_CSS_MT_ALL;
}

void
TBrowserWindow_SetImagePlaceHolderSimpleSettings(TBrowserWindow *self, slim_bool in_simple)
{
	if (in_simple) {
		self->fWindowPref.fPlaceHolderConfig = (SLIM_DEPOT_IMGPH_NOICON_FOR_NOALTTEXT | SLIM_DEPOT_IMGPH_NOICON_FOR_EMPTYALTTEXT | SLIM_DEPOT_IMGPH_NOICON_FOR_VALIDALTTEXT | SLIM_DEPOT_IMGPH_HIDE_LOADFROMLOCAL | SLIM_DEPOT_IMGPH_HIDE_NOALTTEXT);
		self->fWindowPref.fPlaceHolderIconMargin = 1;
		self->fWindowPref.fPlaceHolderDrawMinSize = 11;
	} else {
		self->fWindowPref.fPlaceHolderConfig = SLIM_FLAG_NONE;
		self->fWindowPref.fPlaceHolderIconMargin = SLIM_DEPOT_ICON_MARGIN;
		self->fWindowPref.fPlaceHolderDrawMinSize = SLIM_DEPOT_PH_DRAW_MINSIZE;
	}
}

/* API */

SLIM_API slim_bool
TBrowserWindow_TargetIsInView(TBrowserWindow *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TRect view_r;
	TPageEventTarget *evt;
	slim_bool viewable;

	if (!TBrowserPane_IsStarted(in_pane) || (in_pane->fPaneFlag & SLIM_PANE_WAITING_REUSE))
		return slim_false;

	if (self != in_pane->fBrowserWindow)
		return slim_false;

	viewable = TBrowserPane_WindowViewRect(in_pane, &view_r);
	
	if (!in_pix)
		return viewable;
	
	if (viewable) {
		TPageDepot_SyncEventTargetRectOne(&in_pane->fPageDepot, in_pix);
		evt = TPageDepot_LocateItem(&in_pane->fPageDepot, in_pix);
		viewable = TRect_IntersectRect(&evt->fBoundRect, &view_r, slim_nil);
		TPageDepot_UnlocateItem(&in_pane->fPageDepot, in_pix);
	}

	return viewable;
}


#ifdef SLIM_CONFIG_USE_WIDGET
SLIM_API slim_int
TBrowserWindow_WindowType(TBrowserWindow *self)
{
	slim_pix widget_pix;
	
	widget_pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_WIDGETWINDOW);
	if (widget_pix == slim_pix_nil) {
		return SLIM_BRWIN_TYPE_BROWSER;
	}
	return SLIM_BRWIN_TYPE_WIDGET;
}
#endif /*SLIM_CONFIG_USE_WIDGET*/
