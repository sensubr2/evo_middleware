/*
	browser.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_BROWSER_H_PRIVATE
#define SLIM_WWW_BROWSER_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*
 * PagePref
 */

#define TPagePref_Tidy(self) (slim_memset((self),0,sizeof(TPagePref)))
#define TPagePref_Duplicate(self, out_dest) (slim_memcpy((out_dest),(self),sizeof(TPagePref)))

/*
 * BrowserPane
 */
enum {
	SLIM_PANE_TIDY_DELETE,
	SLIM_PANE_TIDY_CHANGECONTENT,
	SLIM_PANE_TIDY_RENOVATE,
	SLIM_PANE_TIDY_RELOAD
};
#define TBrowserPane_IsProgressActive(self) ((self)->fPaneFlag & SLIM_PANE_IN_PROGRESS)
#define TBrowserPane_IsContentDone(self) ((self)->fPaneFlag & SLIM_PANE_CONTENT_DONE)
#define TBrowserPane_IsStarted(self) ((self)->fPaneFlag & SLIM_PANE_STARTED)
#define TBrowserPane_IsRePageMakeStarted(self) ((self)->fPaneFlag & SLIM_PANE_REPAGEMAKE_BYUSER)

#define TBrowserPane_LockUpdate(self) ((self)->fUpdateLockCount++)
#define TBrowserPane_UnlockUpdate(self) ((self)->fUpdateLockCount--)
#define TBrowserPane_HasInvalidatedRect(self) ((self)->fPaneFlag & SLIM_PANE_HAS_INVALIDATED_RECT)

#define TBrowserPane_SetNextHistoryEntry(self, pix) ((self)->fNextHistoryEntry = (pix))
#define TBrowserPane_NextHistoryEntry(self) ((self)->fNextHistoryEntry)

#define TBrowserPane_OnPaint(self,awsdc,r) (TPageLayout_OnPaint(&(self)->fPageLayout, (awsdc), (r)))
#define TBrowserPane_NotifyUIEvent(self, event) (TPageLayout_NotifyUIEvent(&(self)->fPageLayout, (event)))
#define TBrowserPane_ScrollToRect(self, rect) (TPageLayout_ScrollToRect(&(self)->fPageLayout, (rect)))

#define TBrowserPane_ClearTitle(self) (TBrowserPane_SetTitle((self),slim_nil,SLIM_CHARSET_US_ASCII))
#define TBrowserPane_SetTitleCharSet(self, charset) (TBrowserPane_AWSSetPaneTitle((self),(self)->fTitle,(charset)))
#define TBrowserPane_SetLocation(self, pane, req) TBrowserPane_SetLocationX((self), (pane), (req), slim_pix_nil, slim_nil)
#define TBrowserPane_OpenWindow(self, target_name, by, req) TBrowserPane_OpenWindowX((self), (target_name), (by), (req), slim_pix_nil)

#define TBrowserPane_IsFrameSet(self)	((self)->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_FRAMESET_NEST))
#define TBrowserPane_IsIFrameParent(self)	((self)->fPaneFlag & (SLIM_PANE_IFRAME_PARENT))
#define TBrowserPane_IsIFrame(self)	((self)->fPaneFlag & (SLIM_PANE_IFRAMEROOT))

#define TBrowserPane_NetDoc(self) ((self)->fNetDocChain.fLastNetDoc)
#define TBrowserPane_PageDepot(self) (&(self)->fPageDepot)
#define TBrowserPane_PageEditor(self) (&(self)->fPageLayout.fPageEditor)
#define TBrowserPane_PageOutline(self)	(TBrowserPane_NetDoc(self) ? &TBrowserPane_NetDoc(self)->fPageOutline : (TPageOutline *)slim_nil)
#define TBrowserPane_PageMaker(pane) (&(pane)->fPageMakerStore.uPageMaker)
#define TBrowserPane_BrowserPref(self)	(&(self)->fClass->fBrowser->fPref)
#define TBrowserPane_DataArena(self) (&TBrowserPane_Browser((self))->fDataArena)
#define TBrowserPane_History(self) (&(self)->fBrowserWindow->fHistory)

enum {
	SLIM_PANE_CHARSET_ORIGINAL,
	SLIM_PANE_CHARSET_INTERNAL,
	SLIM_PANE_CHARSETs
};
#define TBrowserPane_CurrentCharSet(self) TBrowserPane_CharSetX((self),SLIM_PANE_CHARSET_ORIGINAL)
#define TBrowserPane_OriginalCharSet(self) TBrowserPane_CharSetX((self),SLIM_PANE_CHARSET_ORIGINAL)
#define TBrowserPane_InternalCharSet(self) TBrowserPane_CharSetX((self),SLIM_PANE_CHARSET_INTERNAL)
#ifdef SLIM_CONFIG_USE_PAGESAVE
#endif

#define TBrowserPane_IsFocused(self)	(TBrowserWindow_FocusedPane((self)->fBrowserWindow) == (self))
#define TBrowserPane_IsTabIndexEnabled(self) (TBrowserPane_BrowserPref(self)->fEnableTabIndex)

enum {
	SLIM_PANE_CLOSENEXT_DELETE,
	SLIM_PANE_CLOSENEXT_REPLACE,
	SLIM_PANE_CLOSENEXT_ABORT,
	SLIM_PANE_CLOSENEXT_UNKNOWN_CONT,
	SLIM_PANE_CLOSENEXT_NO_CONT,
	SLIM_PANE_CLOSENEXT_HANDLE_ERROR,
	SLIM_PANE_CLOSENEXT_ROB,
	SLIM_PANE_CLOSENEXTs
};
#define TBrowserPane_RobNextContent(self) TBrowserPane_CloseNextContent((self),SLIM_PANE_CLOSENEXT_ROB)

#define TBrowserPane_NotifyCurrentContentState(self) TBrowserPane_NotifyContentState((self),slim_false, slim_false)
#define TBrowserPane_NotifyCurrentContentState_Final(self) TBrowserPane_NotifyContentState((self),slim_false, slim_true)
#define TBrowserPane_NotifyNextContentState(self) TBrowserPane_NotifyContentState((self),slim_true, slim_false)
#define TBrowserPane_NotifyNextContentState_Final(self) TBrowserPane_NotifyContentState((self),slim_true, slim_true)

#define TBrowserPaneTraverse_Next(self,pane,dir) TBrowserPaneTraverse_NextX(self,pane,dir,slim_true)

#define TBrowserPane_Mag(self) ((self)->fPanePref.fMag)
#define TBrowserPane_MagNumer(self) ((slim_int)((self)->fPanePref.fMag))
#define TBrowserPane_MagDenom(self) (256)
#define TBrowserPane_TextMag(self) ((self)->fPanePref.fTextMag)
#define TBrowserPane_TextMagNumer(self) ((slim_int)((self)->fPanePref.fTextMag))
#define TBrowserPane_TextMagDenom(self) (256)
#define TBrowserPane_ImageMag(self) ((self)->fPanePref.fImageMag)
#define TBrowserPane_ImageMagNumer(self) ((slim_int)((self)->fPanePref.fImageMag))
#define TBrowserPane_ImageMagDenom(self) (256)
#define TBrowserPane_CSSMediaTypes(self) ((self)->fPanePref.fMediaTypes)
#define TBrowserPane_AutoLoadImageBound(self) ((self)->fPanePref.fAutoLoadImageBound)
#define TBrowserPane_DeleteImageBound(self) ((self)->fPanePref.fDeleteImageBound)
#define TBrowserPane_TableLayout(self) ((self)->fPanePref.fTableLayout)
#define TBrowserPane_BlockHeightPolicy(self) ((self)->fPanePref.fBlockHeightPolicy)
#define TBrowserPane_LineHeightPolicy(self) ((self)->fPanePref.fLineHeightPolicy)
#define TBrowserPane_CSSDPI(self) ((self)->fPanePref.fCSSDPI)
#define TBrowserPane_DocTypeMode(self) ((self)->fPanePref.fDocTypeMode)
#define TBrowserPane_QueryRequestInclMask(self) ((self)->fPanePref.fQueryReqInclMask)
#define TBrowserPane_AltLinkMedia(self) ((self)->fPanePref.fAltLinkMedia)
#define TBrowserPane_NeedAdjustMag(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_MAG)?slim_true:slim_false)
#define TBrowserPane_NeedAdjustTextMag(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_TEXTMAG)?slim_true:slim_false)
#define TBrowserPane_IsFitIntoPane(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_FITINTOPANE)?slim_true:slim_false)
#define TBrowserPane_DisplayTable(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_TABULAR)?slim_false:slim_true)
#define TBrowserPane_EnableEmbed(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_EMBED)?slim_false:slim_true)
#define TBrowserPane_EnableFrameSet(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET)?slim_false:slim_true)
#define TBrowserPane_EnableIFrame(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_IFRAME)?slim_false:slim_true)
#define TBrowserPane_EnableWordWrap(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_WORDWRAP)?slim_false:slim_true)
#define TBrowserPane_EnableKinsoku(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_KINSOKU)?slim_false:slim_true)
#define TBrowserPane_SendCookie(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_SEND_COOKIE)?slim_true:slim_false)
#define TBrowserPane_SendReferer(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_SEND_REFERER)?slim_true:slim_false)
#define TBrowserPane_EnableMetaHTTPEquiv(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_META_HTTP_EQUIV)?slim_false:slim_true)
#define TBrowserPane_EnableReqUncertainIncl(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_UNCERTAIN_INCLUSION)?slim_false:slim_true)
#define TBrowserPane_XHTMLForcedWithNS(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_FORCE_XHTML_WITH_NS)?slim_true:slim_false)
#define TBrowserPane_VirtualCanvasIsEnabled(self) (((self)->fPanePref.fFlag&SLIM_PAGEPREF_FLAG_DISABLE_VIRTUAL_CANVAS)?slim_false:slim_true)

#define TBrowserPane_CSSDisables(self) ((self)->fPanePref.fDepotFlag & SLIM_DEPOT_CSS_DISABLES)
#define TBrowserPane_ScriptDisables(self) ((self)->fPanePref.fDepotFlag & SLIM_DEPOT_SCRIPT_DISABLES)
#define TBrowserPane_DisplayImage(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_IMAGE_NORMAL) != 0 ? slim_false : slim_true)
#define TBrowserPane_DisplayBackgroundImage(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_IMAGE_BACKGROUND) != 0 ? slim_false : slim_true)
#define TBrowserPane_DisplayMarkerImage(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_IMAGE_MARKER) != 0 ? slim_false : slim_true)
#define TBrowserPane_AnimateImage(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_ANIMATION) != 0 ? slim_false : slim_true)
#define TBrowserPane_ImageRectAlt(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_IMGRECT_ALT) != 0 ? slim_false : slim_true)

#ifdef STB_PATCHES_118
#define TBrowserPane_ImageRectFrame(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_IMGRECT_FRAME) != 0 ? slim_false : slim_true)
#define TBrowserPane_ImageDisplayLoadingIcon(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON) != 0 ? slim_false : slim_true)
#endif /* STB_PATCHES_118 */

#define TBrowserPane_EnableBlink(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_BLINK) != 0 ? slim_false : slim_true)
#define TBrowserPane_EnableMarquee(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_DISABLE_MARQUEE) != 0 ? slim_false : slim_true)
#define TBrowserPane_AutoSetFocus(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_AUTO_SET_FOCUS) != 0 ? slim_true : slim_false)
#define TBrowserPane_IgnoreNOSCRIPT(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_IGNORE_NOSCRIPT) != 0 ? slim_true : slim_false)
#define TBrowserPane_QueryStartScript(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_QUERY_START_SCRIPT) != 0 ? slim_true : slim_false)
#define TBrowserPane_EnableUserScript(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_ENABLE_USERSCRIPT) != 0 ? slim_true : slim_false)
#define TBrowserPane_EnableCanvasElement(self) (((self)->fPanePref.fDepotFlag & SLIM_DEPOT_ENABLE_CANVASELEMENT) != 0 ? slim_true : slim_false)

#define TBrowserPane_SlashingFloat(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_SLASHINGFLOAT) != 0 ? slim_true : slim_false)
#define TBrowserPane_RestrictHSpace(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_RESTRICT_HSPACE) != 0 ? slim_true : slim_false)
#define TBrowserPane_RestrictVSpace(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_RESTRICT_VSPACE) != 0 ? slim_true : slim_false)
#define TBrowserPane_RestrictTextIndent(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT) != 0 ? slim_true : slim_false)
#define TBrowserPane_IgnoreDisplayNone(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_IGNORE_DISPLAY_NONE) != 0 ? slim_true : slim_false)
#define TBrowserPane_RevisePosition(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_REVISE_POSITION) != 0 ? slim_true : slim_false)
#define TBrowserPane_ReviseVisibility(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY) != 0 ? slim_true : slim_false)
#define TBrowserPane_ClipCanvasWidth(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_CLIP_CANVAS_WIDTH) != 0 ? slim_true : slim_false)
#define TBrowserPane_RelyCSSPreferredMediaType(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_RELY_CSS_PREFERRED_MEDIATYPE) != 0 ? slim_true : slim_false)
#define TBrowserPane_CSSPreferredMediaType(self) ((self)->fPanePref.fCSSPreferredMediaType)
#define TBrowserPane_BlockWidthPolicy(self) ((self)->fPanePref.fBlockWidthPolicy)
#define TBrowserPane_LuminanceThreshold(self) ((self)->fPanePref.fLuminanceThreshold)
#define TBrowserPane_PlaceHolderConfig(self) ((self)->fPanePref.fPlaceHolderConfig)
#define TBrowserPane_PlaceHolderIconMargin(self) ((self)->fPanePref.fPlaceHolderIconMargin)
#define TBrowserPane_PlaceHolderDrawMinSize(self) ((self)->fPanePref.fPlaceHolderDrawMinSize)
#define TBrowserPane_MinFontSize(self) ((self)->fPanePref.fMinFontSize)
#define TBrowserPane_MaxFontSize(self) ((self)->fPanePref.fMaxFontSize)
#define TBrowserPane_PreliminaryStyle(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_PRELIMINARY_STYLE) != 0 ? slim_true : slim_false)
#define TBrowserPane_EnablePseudoFrame(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_PSEUDOFRAME) != 0 ? slim_true : slim_false)
#define TBrowserPane_FrameWidthPolicy(self) ((self)->fPanePref.fFrameWidthPolicy)
#define TBrowserPane_FrameHeightPolicy(self) ((self)->fPanePref.fFrameHeightPolicy)
#define TBrowserPane_IFrameWidthPolicy(self) ((self)->fPanePref.fIFrameWidthPolicy)
#define TBrowserPane_IFrameHeightPolicy(self) ((self)->fPanePref.fIFrameHeightPolicy)
#define TBrowserPane_CanvasMarginWidth(self) ((self)->fPanePref.fCanvasMarginWidth)
#define TBrowserPane_CanvasMarginHeight(self) ((self)->fPanePref.fCanvasMarginHeight)
#define TBrowserPane_CollapseZeroSizeIFrame(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_COLLAPSE_ZEROSIZE_FRAME) != 0 ? slim_true : slim_false)
#define TBrowserPane_DeleteImageContent(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_DELETE_IMAGE_CONTENT) != 0 ? slim_true : slim_false)
#define TBrowserPane_ColumnRendering(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_COLUMN_RENDERING) != 0 ? slim_true : slim_false)
#define TBrowserPane_TransparentRootPane(self) (((self)->fPanePref.fExtFlag & SLIM_PAGEPREF_EXFLG_TRANSPARENT_ROOT_PANE) != 0 ? slim_true : slim_false)
#define TBrowserPane_SetCheckPolicyProc(self, proc) ((self)->fClass.fCheckPolicyProc = (proc))
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
#define TBrowserPane_SetSessionHistory(self) ((self)->fIsSessionHistory = slim_true)
#define TBrowserPane_ClearSessionHistory(self) ((self)->fIsSessionHistory = slim_false)
#define TBrowserPane_IsSessionHistory(self) ((self)->fIsSessionHistory)
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
#ifdef SLIM_CONFIG_TICKCOUNT_DEBUG
#define SLIM_PANE_SET_STATE(self, state) (SLIM_DP(("Pane(%x) state %d -> %d, count = %d", self, self->fPaneState, state, slimGetTickCount())), \
	(self)->fPaneState = (state))
#define SLIM_PANE_START_COUNT(self, module) { \
	TPaneModuleTickCount *count = &(self)->fTickCount[(module)]; \
	count->fStartTime = slimGetTickCount();}
#define SLIM_PANE_END_COUNT(self, module) { \
	TPaneModuleTickCount *count = &(self)->fTickCount[(module)]; \
	count->fElapsedTime[(self)->fPaneState] += slimGetTickCount() - count->fStartTime; }
#else
#define SLIM_PANE_SET_STATE(self, state) ((void)0)
#define SLIM_PANE_START_COUNT(self, module) ((void)0)
#define SLIM_PANE_END_COUNT(self, module) ((void)0)
#endif

/*
 * BRLocalParam
 */

#define TBRLocalParam_ID(self) ((self)->fID)
#define TBRLocalParam_Tidy(self) ((self)->fTidy ? (*(self)->fTidy)((self)) : (void)0)
#define TBRLocalParam_Init(self, id, tidy) ((self)->fID = (id), (self)->fTidy = (tidy), slim_true)

#define TBrowser_NewLocalParamRoot(self) (TDataArena_NewItem(&(self)->fDataArena,1))
#define TBrowser_DeleteLocalParamRoot(self,pix) (TDataArena_RemoveItem(&(self)->fDataArena,(pix)))
#define TBrowser_LocateLocalParam(self,pix) (TDataArena_LocateItem(&(self)->fDataArena,(pix)))
#define TBrowser_UnlocateLocalParam(self,pix) (TDataArena_UnlocateItem(&(self)->fDataArena,(pix)))
#define TBrowser_LockLocalParam(self,pix) (TDataArena_LockItem(&(self)->fDataArena,(pix)))
#define TBrowser_UnlockLocalParam(self,pix) (TDataArena_UnlockItem(&(self)->fDataArena,(pix)))

/* browser */
#define TBrowser_FindLocalParam(self,id) TBrowser_FindLocalParamX((self),(id),(self)->fLocalParamRoot)
#define TBrowser_AppendLocalParam(self,param,sz) TBrowser_AppendLocalParamX((self),(param),(sz),(self)->fLocalParamRoot)
#define TBrowser_ClearLocalParams(self) TBrowser_ClearLocalParamsX((self),(self)->fLocalParamRoot)

/* window */
enum {
	SLIM_WINLCPRM_WMLCTX = SLIM_BRLCPRM_WINDOW_start
};

#define TBrowserWindow_FindLocalParam(self,id) TBrowser_FindLocalParamX((self)->fApp,(id),(self)->fLocalParamRoot)
#define TBrowserWindow_AppendLocalParam(self,param,sz) TBrowser_AppendLocalParamX((self)->fApp,(param),(sz),(self)->fLocalParamRoot)
#define TBrowserWindow_ClearLocalParams(self) TBrowser_ClearLocalParamsX((self)->fApp,(self)->fLocalParamRoot)
#define TBrowserWindow_DeleteLocalParam(self,id) TBrowser_DeleteLocalParam((self)->fApp,(id))

/* pane */
#define SLIM_PANELCPRM_FLAG_USE_HISTORY	0x0001

enum {
	SLIM_PANELCPRM_WMLVARTABLE = SLIM_BRLCPRM_PANE_start,
	SLIM_PANELCPRM_JAVASCRIPTSCHEME
};

#define TPaneLocalParam_DoesUseHistory(self)((self)->fFlag & SLIM_PANELCPRM_FLAG_USE_HISTORY)
#define TPaneLocalParam_UseHistory(self) ((self)->fFlag |= SLIM_PANELCPRM_FLAG_USE_HISTORY)
#define TPaneLocalParam_DoNotUseHistory(self) ((self)->fFlag &= ~SLIM_PANELCPRM_FLAG_USE_HISTORY)
#define TPaneLocalParam_Tidy(self) (TBRLocalParam_Tidy(&(self)->fBase))

#define TBrowserPane_FindLocalParam(self,id) TBrowser_FindLocalParamX(TBrowserPane_Browser((self)),(id),(self)->fCurrentLocalParams)
#define TBrowserPane_FindNextLocalParam(self,id) TBrowser_FindLocalParamX(TBrowserPane_Browser((self)),(id),(self)->fNextLocalParams)
#define TBrowserPane_AppendLocalParam(self,param) TBrowserPane_AppendLocalParamX((self),(param),slim_false)
#define TBrowserPane_AppendNextLocalParam(self,param) TBrowserPane_AppendLocalParamX((self),(param),slim_true)
#define TBrowserPane_ClearLocalParams(self) TBrowser_ClearLocalParamsX(TBrowserPane_Browser((self)),(self)->fCurrentLocalParams)
#define TBrowserPane_ClearNextLocalParams(self) TBrowser_ClearLocalParamsX(TBrowserPane_Browser((self)),(self)->fNextLocalParams)
#define TBrowserPane_LockLocalParam(self, pix) (TBrowser_LockLocalParam(TBrowserPane_Browser(self), (pix)))
#define TBrowserPane_UnlockLocalParam(self, pix) (TBrowser_UnlockLocalParam(TBrowserPane_Browser(self), (pix)))
#define TBrowserPane_DeleteLocalParam(self, pix) (TBrowser_DeleteLocalParam(TBrowserPane_Browser(self), (pix)))

/*
 * BrowserWindow
 */

#define TBrowserWindow_IsProgressActive(self) ((self)->fWindowFlag & SLIM_BRWIN_FLAG_IN_PROGRESS)
#define TBrowserWindow_WritingCacheIsInhibited(self) ((self)->fWindowFlag & SLIM_BRWIN_FLAG_INHIBIT_WRITING_CACHE)

#define TBrowserWindow_FocusedTarget(self) ((self)->fFocusedPane->fFocusedEventTarget)

#define SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN		0x00000001
#define SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL	0x00000002
#define SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT		0x00000004
#define SLIM_WINDOW_SETFOCUS_FLAG_CLICK			0x00000008

#define TBrowserWindow_SetFocus(self, in_pane, in_pix) (TBrowserWindow_SetFocusX((self), (in_pane), (in_pix), 0, 0, SLIM_FLAG_NONE))
#define TBrowserWindow_SetFocusScrollBy(self, in_pane, in_pix, in_dx, in_dy) (TBrowserWindow_SetFocusX((self), (in_pane), (in_pix), (in_dx), (in_dy), SLIM_FLAG_NONE))

#define SLIM_WINDOW_INCDECDOCPROG_INCLUSION	0x00000001
#define SLIM_WINDOW_INCDECDOCPROG_NEXTCONTENT	0x00000002
#define SLIM_WINDOW_INCDECDOCPROG_NO_CONTERR	0x00000004

#define TBrowserWindow_IncrInclDocProgressCount(self, in_pane, in_content)	\
	TBrowserWindow_IncrDecrDocProgressCount(self, 1, in_pane, in_content, SLIM_WINDOW_INCDECDOCPROG_INCLUSION)
#define TBrowserWindow_DecrInclDocProgressCount(self, in_pane, in_content)	\
	TBrowserWindow_IncrDecrDocProgressCount(self, -1, in_pane, in_content, SLIM_WINDOW_INCDECDOCPROG_INCLUSION)
#define TBrowserWindow_IncrRootDocProgressCount(self, in_pane, in_content)	\
	TBrowserWindow_IncrDecrDocProgressCount(self, 1, in_pane, in_content, SLIM_FLAG_NONE)
#define TBrowserWindow_DecrRootDocProgressCount(self, in_pane, in_content)	\
	TBrowserWindow_IncrDecrDocProgressCount(self, -1, in_pane, in_content, SLIM_FLAG_NONE)
#define TBrowserWindow_IncrNextDocProgressCount(self, in_pane, in_content)	\
	TBrowserWindow_IncrDecrDocProgressCount(self, 1, in_pane, in_content, SLIM_WINDOW_INCDECDOCPROG_NEXTCONTENT)
#define TBrowserWindow_DecrNextDocProgressCount(self, in_pane, in_content)	\
	TBrowserWindow_IncrDecrDocProgressCount(self, -1, in_pane, in_content, SLIM_WINDOW_INCDECDOCPROG_NEXTCONTENT)

#define TBrowserWindow_IsInProgress(self) ((self)->fDocumentProgressCount > 0)
#define TBrowserWindow_HasNextFrame(self) (TBrowserWindow_HasNextFrameX((self), slim_false))
#define TBrowserWindow_NextFrame(self) (TBrowserWindow_NextFrameX((self), slim_false))
#define TBrowserWindow_PrevFrame(self) (TBrowserWindow_PrevFrameX((self), slim_false))
#define TBrowserWindow_HasNextSplitFrame(self) (TBrowserWindow_HasNextFrameX((self), slim_true))
#define TBrowserWindow_NextSplitFrame(self) (TBrowserWindow_NextFrameX((self), slim_true))
#define TBrowserWindow_PrevSplitFrame(self) (TBrowserWindow_PrevFrameX((self), slim_true))

#define TBrowserWindow_SetFitIntoPane(self, in_fit) ((self)->fWindowPref.fFlag=((in_fit)?((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_FITINTOPANE):((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_FITINTOPANE)))
#define TBrowserWindow_SetDisplayTable(self, in_display) ((self)->fWindowPref.fFlag=((in_display)?((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_DISABLE_TABULAR):((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_DISABLE_TABULAR)))
#define TBrowserWindow_SetEnableEmbed(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_DISABLE_EMBED):((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_DISABLE_EMBED)))
#define TBrowserWindow_SetEnableFrameSet(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET):((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_DISABLE_FRAMESET)))
#define TBrowserWindow_SetEnableIFrame(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_DISABLE_IFRAME):((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_DISABLE_IFRAME)))
#define TBrowserWindow_SetWordWrap(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_DISABLE_WORDWRAP):((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_DISABLE_WORDWRAP)))
#define TBrowserWindow_SetKinsoku(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_DISABLE_KINSOKU):((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_DISABLE_KINSOKU)))
#define TBrowserWindow_SetSendCookie(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_SEND_COOKIE):((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_SEND_COOKIE)))
#define TBrowserWindow_SetSendReferer(self, in_enable) ((self)->fWindowPref.fFlag=((in_enable)?((self)->fWindowPref.fFlag|SLIM_PAGEPREF_FLAG_SEND_REFERER):((self)->fWindowPref.fFlag&~SLIM_PAGEPREF_FLAG_SEND_REFERER)))

#define TBrowserWindow_SetImageDisables(self, in_disables) ((self)->fWindowPref.fDepotFlag=(((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_IMAGE_DISABLES)|in_disables))
#define TBrowserWindow_SetWaitDecodeImage(self, in_mode) ((self)->fWindowPref.fWaitDecodeImage = (in_mode))
#define TBrowserWindow_SetAnimateImage(self, in_animate) ((self)->fWindowPref.fDepotFlag=((in_animate)?((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_DISABLE_ANIMATION):((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_DISABLE_ANIMATION)))
#define TBrowserWindow_SetImageRectAlt(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_DISABLE_IMGRECT_ALT):((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_DISABLE_IMGRECT_ALT)))

#ifdef STB_PATCHES_118
#define TBrowserWindow_SetImageRectFrame(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_DISABLE_IMGRECT_FRAME):((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_DISABLE_IMGRECT_FRAME)))
#define TBrowserWindow_SetImageDisplayLoadingIcon(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON):((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_DISABLE_IMAGE_DISP_LOAD_ICON)))
#endif /* STB_PATCHES_118 */

#define TBrowserWindow_SetEnableBlink(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_DISABLE_BLINK):((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_DISABLE_BLINK)))
#define TBrowserWindow_SetEnableMarquee(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_DISABLE_MARQUEE):((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_DISABLE_MARQUEE)))
#define TBrowserWindow_SetCSSDisables(self, in_disables) ((self)->fWindowPref.fDepotFlag=(((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_CSS_DISABLES)|in_disables))
#define TBrowserWindow_SetScriptDisables(self, in_disables) ((self)->fWindowPref.fDepotFlag=(((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_SCRIPT_DISABLES)|in_disables))
#define TBrowserWindow_SetAutoSetFocus(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_AUTO_SET_FOCUS):((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_AUTO_SET_FOCUS)))
#define TBrowserWindow_SetEnableUserScript(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_ENABLE_USERSCRIPT):((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_ENABLE_USERSCRIPT)))
#define TBrowserWindow_SetEnableCanvasElement(self, in_enable) ((self)->fWindowPref.fDepotFlag=((in_enable)?((self)->fWindowPref.fDepotFlag|SLIM_DEPOT_ENABLE_CANVASELEMENT):((self)->fWindowPref.fDepotFlag&~SLIM_DEPOT_ENABLE_CANVASELEMENT)))

#define TBrowserWindow_SetAutoLoadImageBound(self, in_bound) ((self)->fWindowPref.fAutoLoadImageBound=(in_bound))
#define TBrowserWindow_SetTableLayout(self, in_layout) ((self)->fWindowPref.fTableLayout=(in_layout))
#define TBrowserWindow_SetBlockHeightPolicy(self, in_policy) ((self)->fWindowPref.fBlockHeightPolicy=(in_policy))
#define TBrowserWindow_SetLineHeightPolicy(self, in_policy) ((self)->fWindowPref.fLineHeightPolicy=(in_policy))
#define TBrowserWindow_SetCSSDPI(self, in_dpi) ((self)->fWindowPref.fCSSDPI=(in_dpi))
#define TBrowserWindow_SetDocTypeMode(self, in_mode) ((self)->fWindowPref.fDocTypeMode=(in_mode))
#define TBrowserWindow_SetQueryRequestInclMask(self, in_mask) ((self)->fWindowPref.fQueryReqInclMask=(in_mask))

#define TBrowserWindow_SetSlashingFloat(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_SLASHINGFLOAT):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_SLASHINGFLOAT)))
#define TBrowserWindow_SetRestrictHSpace(self, in_disable) ((self)->fWindowPref.fExtFlag=((in_disable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_RESTRICT_HSPACE):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_RESTRICT_HSPACE)))
#define TBrowserWindow_SetRestrictVSpace(self, in_disable) ((self)->fWindowPref.fExtFlag=((in_disable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_RESTRICT_VSPACE):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_RESTRICT_VSPACE)))
#define TBrowserWindow_SetRestrictTextIndent(self, in_disable) ((self)->fWindowPref.fExtFlag=((in_disable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT)))
#define TBrowserWindow_SetIgnoreDisplayNone(self, in_ignore) ((self)->fWindowPref.fExtFlag=((in_ignore)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_IGNORE_DISPLAY_NONE):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_IGNORE_DISPLAY_NONE)))
#define TBrowserWindow_SetRevisePosition(self, in_ignore) ((self)->fWindowPref.fExtFlag=((in_ignore)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_REVISE_POSITION):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_REVISE_POSITION)))
#define TBrowserWindow_SetReviseVisibility(self, in_ignore) ((self)->fWindowPref.fExtFlag=((in_ignore)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY)))
#define TBrowserWindow_SetClipCanvasWidth(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_CLIP_CANVAS_WIDTH):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_CLIP_CANVAS_WIDTH)))
#define TBrowserWindow_SetRelyCSSPreferredMediaType(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_RELY_CSS_PREFERRED_MEDIATYPE):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_RELY_CSS_PREFERRED_MEDIATYPE)))
#define TBrowserWindow_SetCSSPreferredMediaType(self, in_mediatype) ((self)->fWindowPref.fCSSPreferredMediaType=(in_mediatype))
#define TBrowserWindow_SetBlockWidthPolicy(self, in_policy) ((self)->fWindowPref.fBlockWidthPolicy=(in_policy))
#define TBrowserWindow_SetLuminanceThreshold(self, in_threshold) ((self)->fWindowPref.fLuminanceThreshold=(in_threshold))
#define TBrowserWindow_SetPlaceHolderConfig(self, in_flag) ((self)->fWindowPref.fPlaceHolderConfig=(in_flag))
#define TBrowserWindow_SetPlaceHolderIconMargin(self, in_margin) ((self)->fWindowPref.fPlaceHolderIconMargin=(in_margin))
#define TBrowserWindow_SetPlaceHolderDrawMinSize(self, in_size) ((self)->fWindowPref.fPlaceHolderDrawMinSize=(in_size))
#define TBrowserWindow_SetMinFontSize(self, size) ((self)->fWindowPref.fMinFontSize=(size))
#define TBrowserWindow_SetMaxFontSize(self, size) ((self)->fWindowPref.fMaxFontSize=(size))
#define TBrowserWindow_SetPreliminaryStyle(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_PRELIMINARY_STYLE):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_PRELIMINARY_STYLE)))
#define TBrowserWindow_SlashingFloat(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_SLASHINGFLOAT) != 0 ? slim_true : slim_false)
#define TBrowserWindow_RestrictHSpace(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_RESTRICT_HSPACE) != 0 ? slim_true : slim_false)
#define TBrowserWindow_RestrictVSpace(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_RESTRICT_VSPACE) != 0 ? slim_true : slim_false)
#define TBrowserWindow_RestrictTextIndent(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_RESTRICT_TEXTINDENT) != 0 ? slim_true : slim_false)
#define TBrowserWindow_IgnoreDisplayNone(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_IGNORE_DISPLAY_NONE) != 0 ? slim_true : slim_false)
#define TBrowserWindow_RevisePosition(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_REVISE_POSITION) != 0 ? slim_true : slim_false)
#define TBrowserWindow_ClipCanvasWidth(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_CLIP_CANVAS_WIDTH) != 0 ? slim_true : slim_false)
#define TBrowserWindow_ReviseVisibility(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_REVISE_VISIBILITY) != 0 ? slim_true : slim_false)
#define TBrowserWindow_RelyCSSPreferredMediaType(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_RELY_CSS_PREFERRED_MEDIATYPE) != 0 ? slim_true : slim_false)
#define TBrowserWindow_CSSPreferredMediaType(self) ((self)->fWindowPref.fCSSPreferredMediaType)
#define TBrowserWindow_BlockWidthPolicy(self) ((self)->fWindowPref.fBlockWidthPolicy)
#define TBrowserWindow_LuminanceThreshold(self) ((self)->fWindowPref.fLuminanceThreshold)
#define TBrowserWindow_PlaceHolderConfig(self) ((self)->fWindowPref.fPlaceHolderConfig)
#define TBrowserWindow_PlaceHolderIconMargin(self) ((self)->fWindowPref.fPlaceHolderIconMargin)
#define TBrowserWindow_PlaceHolderDrawMinSize(self) ((self)->fWindowPref.fPlaceHolderDrawMinSize)
#define TBrowserWindow_MinFontSize(self) ((self)->fWindowPref.fMinFontSize)
#define TBrowserWindow_MaxFontSize(self) ((self)->fWindowPref.fMaxFontSize)
#define TBrowserWindow_PreliminaryStyle(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_PRELIMINARY_STYLE) != 0 ? slim_true : slim_false)
#define TBrowserWindow_SetEnablePseudoFrame(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_PSEUDOFRAME):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_PSEUDOFRAME)))
#define TBrowserWindow_SetFrameWidthPolicy(self, in_policy) ((self)->fWindowPref.fFrameWidthPolicy=(in_policy))
#define TBrowserWindow_SetFrameHeightPolicy(self, in_policy) ((self)->fWindowPref.fFrameHeightPolicy=(in_policy))
#define TBrowserWindow_SetIFrameWidthPolicy(self, in_policy) ((self)->fWindowPref.fIFrameWidthPolicy=(in_policy))
#define TBrowserWindow_SetIFrameHeightPolicy(self, in_policy) ((self)->fWindowPref.fIFrameHeightPolicy=(in_policy))
#define TBrowserWindow_SetCanvasMarginWidth(self, in_width) ((self)->fWindowPref.fCanvasMarginWidth=(in_width))
#define TBrowserWindow_SetCanvasMarginHeight(self, in_height) ((self)->fWindowPref.fCanvasMarginHeight=(in_height))
#define TBrowserWindow_SetCollapseZeroSizeIFrame(self, in_collapse) ((self)->fWindowPref.fExtFlag=((in_collapse)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_COLLAPSE_ZEROSIZE_FRAME):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_COLLAPSE_ZEROSIZE_FRAME)))
#define TBrowserWindow_SetDeleteImageContent(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_DELETE_IMAGE_CONTENT):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_DELETE_IMAGE_CONTENT)))
#define TBrowserWindow_EnablePseudoFrame(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_PSEUDOFRAME) != 0 ? slim_true : slim_false)
#define TBrowserWindow_FrameWidthPolicy(self) ((self)->fWindowPref.fFrameWidthPolicy)
#define TBrowserWindow_FrameHeightPolicy(self) ((self)->fWindowPref.fFrameHeightPolicy)
#define TBrowserWindow_IFrameWidthPolicy(self) ((self)->fWindowPref.fIFrameWidthPolicy)
#define TBrowserWindow_IFrameHeightPolicy(self) ((self)->fWindowPref.fIFrameHeightPolicy)
#define TBrowserWindow_CanvasMarginWidth(self) ((self)->fWindowPref.fCanvasMarginWidth)
#define TBrowserWindow_CanvasMarginHeight(self) ((self)->fWindowPref.fCanvasMarginHeight)
#define TBrowserWindow_CollapseZeroSizeIFrame(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_COLLAPSE_ZEROSIZE_FRAME) != 0 ? slim_true : slim_false)
#define TBrowserWindow_DeleteImageContent(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_DELETE_IMAGE_CONTENT) != 0 ? slim_true : slim_false)
#define TBrowserWindow_SetColumnRendering(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_COLUMN_RENDERING):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_COLUMN_RENDERING)))
#define TBrowserWindow_ColumnRendering(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_COLUMN_RENDERING) != 0 ? slim_true : slim_false)
#define TBrowserWindow_SetTransparentRootPane(self, in_enable) ((self)->fWindowPref.fExtFlag=((in_enable)?((self)->fWindowPref.fExtFlag|SLIM_PAGEPREF_EXFLG_TRANSPARENT_ROOT_PANE):((self)->fWindowPref.fExtFlag&~SLIM_PAGEPREF_EXFLG_TRANSPARENT_ROOT_PANE)))
#define TBrowserWindow_TransparentRootPane(self) (((self)->fWindowPref.fExtFlag & SLIM_PAGEPREF_EXFLG_TRANSPARENT_ROOT_PANE) != 0 ? slim_true : slim_false)


#define TBrowserWindow_Abort(self, flag) TBrowserPane_Abort((self)->fRootPane,(flag))

/*
 * WWWAutoCrawler
 */
#define TWWWAutoCrawler_SetLocationWithPostData(self,method,url,len,postdata,by) (TWWWAutoCrawler_SetLocationX((self),(method),(url),(len),slim_nil,SLIM_CHARSET_UNKNOWN,(postdata),(by)))

/*
 * FocusMoveInfo
 */

/*
 * BrowserTimerImpl
 */
#define TBrowserTimerImpl_SetTimer(self,time,proc,arg) (!(self)->fSetTimer ? (TBrowserTimer)slim_nil : (*(self)->fSetTimer)((self),(time),(proc),(arg)))
#define TBrowserTimerImpl_KillTimer(self,timer) (!(self)->fKillTimer ? slim_false : (*(self)->fKillTimer)((self),(timer)))

/*
 * Browser
 */
#define SLIM_CONFIG_BROWSER_MEMORY_CRISIS_RESERVE	\
	(4 * SLIM_MEMORY_BSIZE + \
	 SLIM_ROUNDUP_P2(sizeof(iTContent), SLIM_MEMORY_BSIZE) + \
	 SLIM_ROUNDUP_P2(sizeof(iTContentSpec), SLIM_MEMORY_BSIZE) * 2 /* safe factor */)


/* progress */
#define TBrowser_IsProgressActive(self) ((self)->fBrowserFlag & SLIM_BROWSER_IN_PROGRESS)

/* memory crisis */
#define TBrowser_CommandPostNoMemory(self, cmd) TBrowserCommandQueue_UnshiftNoMem(&(self)->fCommandQueue, cmd)
#define TBrowser_CommandPostImageNoMemory(self, cmd) TBrowserCommandQueue_UnshiftNoMemImg(&(self)->fCommandQueue, cmd)
#ifdef SLIM_MEM_CRISIS_FAILED_CHECK
#define TBrowser_SetMemCrisisFailed(self) ((self)->fBrowserFlag |= SLIM_BROWSER_MEMCRISIS_FAILED)
#define TBrowser_ClearMemCrisisFailed(self) ((self)->fBrowserFlag &= ~SLIM_BROWSER_MEMCRISIS_FAILED)
#define TBrowser_HasMemCrisisFailed(self) ((self)->fBrowserFlag & SLIM_BROWSER_MEMCRISIS_FAILED)
#endif /* SLIM_MEM_CRISIS_FAILED_CHECK */

/* setting */

/* expired content string */
#define SLIM_BROWSER_EXPIRED_CONTENT_STRING		SLIM_T("<html><body>Content is expired.</body></html>")

/* null window */
#define TBrowser_SetNullWindowLocation(self,window,method,url,len,postdata,by) (TBrowser_SetNullWindowLocationX((self),(window),(method),(url),(len),slim_nil,SLIM_CHARSET_UNKNOWN,(postdata),(by)))
#define TBrowser_SetNullWindowLocationWithReferer(self,window,method,url,len,referer,postdata,by) (TBrowser_SetNullWindowLocationX((self),(window),(method),(url),(len),(referer),SLIM_CHARSET_UNKNOWN,(postdata),(by)))

/* accessor */
#define TBrowser_HTTPChannelClass(self)		(&((self)->fHTTPChannelClass))
#define TBrowser_HTTPStreamPool(self)		(&((self)->fHTTPChannelClass.fStreamClass.fStreamPool))
#define TBrowser_CommandQueue(self)			(&((self)->fCommandQueue))

/* event param */
typedef void (*TBrowserEventParam_TidyValueProc)(TBrowser *self, slim_opaque in_value, slim_opaque in_aux);

struct TBrowserEventParamHolder_ {
	slim_int fRefCount;
};
typedef struct TBrowserEventParamHolder_ TBrowserEventParamHolder;

struct TBrowserEventParam_ {
	TFixedString fName;
	slim_opaque fValue;
	TBrowserEventParam_TidyValueProc fTidyProc;
	slim_opaque fAuxParam;
};
typedef struct TBrowserEventParam_ TBrowserEventParam;

#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
#define TBrowser_IsYielded(self) ((self)->fIsYielded)
#define TBrowser_SetIsYielded(self,yield) (((self)->fIsYielded)=(yield))
#endif

/* progress log */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
enum {
	/* all */
	SLIM_LOGGING_ALL = 0,
	/* global */
	SLIM_LOGGING_CONTENT,
	SLIM_LOGGING_PREPROGRESS,
	/* sum of panes */
	SLIM_LOGGING_INCLUSION_PREPARE,
	SLIM_LOGGING_INCLUSION_DECODE,
	SLIM_LOGGING_INCLUSION_DISPLAY,
	SLIM_LOGGING_SCRIPT,
	SLIM_LOGGING_EVENT,
	SLIM_LOGGING_TIMER,
	SLIM_LOGGING_NETDOC,
	SLIM_LOGGING_STYLESHEET,
	SLIM_LOGGING_PAGEMAKER,
	SLIM_LOGGING_LAYOUT,
	/* global again */
	SLIM_LOGGING_POSTPROGRESS,
	SLIM_LOGGINGS
};

#endif /* SLIM_CONFIG_LOGGING_PROGRESS_TIME */

SLIM_END_C_LINKAGE

#endif
