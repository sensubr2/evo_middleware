/*
	slim_layout.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#include <slim/private/libplate.h>
#endif

/* function */

static void
TPageLayout_InitCanvasStyle(TPageLayout *self)
{
	
#ifndef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
		if (TPageLayout_IsTransparentCanvas(self)) {
			self->fCanvasBackgroundColor = SLIM_COLOR_TRANSPARENT;
		} else {
			self->fCanvasBackgroundColor = SLIM_COLOR_WHITE;	/* Ugh!: config */
		}
#endif
	
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
#ifdef STB_PATCHES_183
	self->fCanvasBackgroundColor = SLIM_COLOR_TRANSPARENT;	
#else	
		self->fCanvasBackgroundColor = SLIM_COLOR_TRANSPARENT|0x00FFFFFF;	/* Ugh!: config */
#endif 
	/*#else*/
	/*	self->fCanvasBackgroundColor = SLIM_COLOR_WHITE;*/	/* Ugh!: config */
#endif	
	
	self->fCanvasStyle.fBackgroundImage = slim_pix_nil;
}

static slim_int
TPageLayout_ScrollingX(TPageLayout *self)
{
	slim_int r;

	switch ((self->fFlag & SLIM_LAYOUT_SCROLLING_X_ONCE_MASK)){
	case SLIM_LAYOUT_SCROLLING_X_ONCE_AUTO:
		r = SLIM_LAYOUT_SCROLLING_X_AUTO;
		break;
	case SLIM_LAYOUT_SCROLLING_X_ONCE_YES:
		r = SLIM_LAYOUT_SCROLLING_X_YES;
		break;
	case SLIM_LAYOUT_SCROLLING_X_ONCE_NO:
		r = SLIM_LAYOUT_SCROLLING_X_NO;
		break;
	default:
		r = (self->fFlag & SLIM_LAYOUT_SCROLLING_X_MASK);
		break;
	}
	return r;
}

static slim_int
TPageLayout_ScrollingY(TPageLayout *self)
{
	slim_int r;

	switch ((self->fFlag & SLIM_LAYOUT_SCROLLING_Y_ONCE_MASK)){
	case SLIM_LAYOUT_SCROLLING_Y_ONCE_AUTO:
		r = SLIM_LAYOUT_SCROLLING_Y_AUTO;
		break;
	case SLIM_LAYOUT_SCROLLING_Y_ONCE_YES:
		r = SLIM_LAYOUT_SCROLLING_Y_YES;
		break;
	case SLIM_LAYOUT_SCROLLING_Y_ONCE_NO:
		r = SLIM_LAYOUT_SCROLLING_Y_NO;
		break;
	default:
		r = (self->fFlag & SLIM_LAYOUT_SCROLLING_Y_MASK);
		break;
	}
	return r;
}


slim_bool
TPageLayout_NeedIgnoreVScrollBar(TPageLayout *self)
{
	slim_int policy;

	if ((self->fPane->fPaneFlag & SLIM_PANE_IFRAMEROOT) == SLIM_FLAG_NONE)
		return slim_false;
	if (self->fPane == self->fPane->fBrowserWindow->fRootPane)
		return slim_false;
	if (self->fPane == self->fPane->fBrowserWindow->fSelectedPane)
		return slim_false;

	if ((self->fPane->fPaneFlag & SLIM_PANE_PSEUDO_FRAME) != SLIM_FLAG_NONE) {
		policy = TBrowserPane_FrameHeightPolicy(self->fPane);
		switch (policy) {
		case SLIM_PREF_FRAMEHEIGHTPOLICY_NORMAL:
		default:
			return slim_false;
		case SLIM_PREF_FRAMEHEIGHTPOLICY_FIT:
		case SLIM_PREF_FRAMEHEIGHTPOLICY_STRETCH:
			return slim_true;
		}
	} else {
		policy = TBrowserPane_IFrameHeightPolicy(self->fPane);
		switch (policy) {
		case SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL:
		default:
			return slim_false;
		case SLIM_PREF_IFRAMEHEIGHTPOLICY_FIT:
		case SLIM_PREF_IFRAMEHEIGHTPOLICY_STRETCH:
			return slim_true;
		}
	}
}

slim_bool
TPageLayout_NeedIgnoreHScrollBar(TPageLayout *self)
{
	slim_int policy;

	if (TBrowserPane_ClipCanvasWidth(self->fPane) &&
		self->fViewPortWidth >= self->fRootBlockWidth)
		return slim_true;
	if ((self->fPane->fPaneFlag & SLIM_PANE_IFRAMEROOT) == SLIM_FLAG_NONE)
		return slim_false;
	if (self->fPane == self->fPane->fBrowserWindow->fRootPane)
		return slim_false;
	if (self->fPane == self->fPane->fBrowserWindow->fSelectedPane)
		return slim_false;

	if ((self->fPane->fPaneFlag & SLIM_PANE_PSEUDO_FRAME) != SLIM_FLAG_NONE) {
		policy = TBrowserPane_FrameWidthPolicy(self->fPane);
		switch (policy) {
		case SLIM_PREF_FRAMEWIDTHPOLICY_NORMAL:
		default:
			return slim_false;
		case SLIM_PREF_FRAMEWIDTHPOLICY_STRETCH:
		case SLIM_PREF_FRAMEWIDTHPOLICY_FILL:
			return slim_true;
		}
	} else {
		policy = TBrowserPane_IFrameWidthPolicy(self->fPane);
		switch (policy) {
		case SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL:
		default:
			return slim_false;
		case SLIM_PREF_IFRAMEWIDTHPOLICY_STRETCH:
		case SLIM_PREF_IFRAMEWIDTHPOLICY_FILL:
			return slim_true;
		}
	}
}

static void
TPageLayout_ShowPaneScroll(TPageLayout *self, slim_int in_flag)
{
	slim_int flag;

	flag = in_flag;
	if ((flag & SLIM_AWS_PANE_VSCROLL) != SLIM_FLAG_NONE) {
		if (TPageLayout_NeedIgnoreVScrollBar(self))
			flag &= ~SLIM_AWS_PANE_VSCROLL;
	}
	if ((flag & SLIM_AWS_PANE_HSCROLL) != SLIM_FLAG_NONE) {
		if (TPageLayout_NeedIgnoreHScrollBar(self))
			flag &= ~SLIM_AWS_PANE_HSCROLL;
	}
	if (flag != SLIM_FLAG_NONE) {
		TBrowserPane_AWSShowPaneScroll(self->fPane, flag, slim_true);
	}
}

/* API */

void
PageLayout_Initialize(TPageLayoutClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TPageLayoutClass));
#ifdef STB_PATCHES_170
	in_class->fFlag = SLIM_LAYOUT_TRANSPARENT_CANVAS;
#else
	in_class->fFlag = SLIM_FLAG_NONE;
#endif
	in_class->fColumnRenderingAvailWidth = -1;
}

void
PageLayout_Finalize(TPageLayoutClass *in_class)
{
}

void
TPageLayout_Initialize(TPageLayout *in_obj, TPageLayoutClass *in_class, TBrowserPane *in_pane)
{
	slim_memset(in_obj, 0, sizeof(TPageLayout));
	in_obj->fClass = in_class;
	in_obj->fPane = in_pane;
	in_obj->fPendingDisplayLeft = in_obj->fPendingDisplayTop = in_obj->fPendingFocusIndex = -1;
	in_obj->fTrackingDisplayLeft = in_obj->fTrackingDisplayTop = in_obj->fTrackingFocusOffset = -1;
	in_obj->fTrackingFocusTarget = slim_pix_nil;
#ifdef STB_PATCHES_170
	in_obj->fFlag = SLIM_LAYOUT_TRANSPARENT_CANVAS;
#endif
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */	
	TPageLayout_InitCanvasStyle(in_obj);
	TPageEditor_Initialize(&in_obj->fPageEditor, in_pane->fClass->fPageEditorClass, in_pane);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
}

void
TPageLayout_Finalize(TPageLayout *self)
{
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	TPageEditor_Finalize(&self->fPageEditor);
	TPageLayout_Tidy(self);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
}

void
TPageLayout_SetMarginAndScrolling(TPageLayout *self, slim_int in_margin_width, slim_int in_margin_height,
	slim_int in_scrolling)
{
	self->fFlag &= ~SLIM_LAYOUT_SCROLLING_MASK;
	self->fFlag |= in_scrolling;
	self->fReqMarginWidth = in_margin_width;
	self->fReqMarginHeight = in_margin_height;
}

void
TPageLayout_GetMarginAndScrolling(TPageLayout *self, slim_int *out_margin_width, slim_int *out_margin_height,
	slim_int *out_scrolling)
{
	*out_scrolling = self->fFlag & SLIM_LAYOUT_SCROLLING_MASK;
	*out_margin_width = self->fReqMarginWidth;
	*out_margin_height = self->fReqMarginHeight;
}

slim_int
TPageLayout_ContentWidth(TPageLayout *self)
{
	slim_int width, height;

	if ((self->fFlag & SLIM_LAYOUT_STARTED) == SLIM_LAYOUT_STARTED) {
		width = self->fViewPortWidth;
	} else {
		TBrowserPane_AWSGetPaneGeometry(self->fPane, &width, &height);
	}

	if ((self->fFlag & SLIM_LAYOUT_HAS_V_SCROLL) ||
		TPageLayout_ScrollingY(self) != SLIM_LAYOUT_SCROLLING_Y_AUTO)
		return width;
	else
		return width + self->fVScrollBarWidth;
			/* Ugh!: what if frame width is narrower than self->fClass->fVScrollBarWidth */
}

slim_int
TPageLayout_ContentHeight(TPageLayout *self)
{
	slim_int width, height;

	if ((self->fFlag & SLIM_LAYOUT_STARTED) == SLIM_LAYOUT_STARTED) {
		height = self->fViewPortHeight;
	} else {
		TBrowserPane_AWSGetPaneGeometry(self->fPane, &width, &height);
	}

	if ((self->fFlag & SLIM_LAYOUT_HAS_H_SCROLL) ||
		TPageLayout_ScrollingX(self) != SLIM_LAYOUT_SCROLLING_X_AUTO)
		return height;
	else
		return height + self->fHScrollBarHeight;
			/* Ugh!: what if frame height is narrower than self->fClass->fHScrollBarWidth */
}

void
TPageLayout_ContentRect(TPageLayout *self, TRect *out_r)
{
	TRect_SetXYWH(out_r, 0, 0, TPageLayout_ContentWidth(self), TPageLayout_ContentHeight(self));
}

slim_int
TPageLayout_CalcColumnRenderingAvailWidth(TPageLayout *self, slim_int in_viewport_width) 
{
	slim_int avail_width, viewport_w, root_viewport_w;
		
	if (self->fClass->fColumnRenderingAvailWidth > 0) {
		avail_width = self->fClass->fColumnRenderingAvailWidth;
	} else { 
		root_viewport_w = TPageLayout_ViewPortWidth(&TBrowserWindow_RootPane(TBrowserPane_BrowserWindow(self->fPane))->fPageLayout);
		viewport_w = SLIM_MIN(in_viewport_width, root_viewport_w);
		avail_width = viewport_w;
	}

	avail_width -= 2*TBrowserPane_CanvasMarginWidth(self->fPageEditor.fPane);
	if (avail_width < 0)
		avail_width = 0;
	return avail_width;
}

static void
TPageLayout_InitColumnRenderingAvailWidth(TPageLayout *self)
{
	slim_int viewport_w;
	viewport_w = TPageLayout_ViewPortWidth(self);
	self->fColumnRenderingAvailWidth = TPageLayout_CalcColumnRenderingAvailWidth(self, viewport_w);
}

static void
TPageLayout_SetOverflowScrollBarSize(TPageLayout *self)
{
	/* reserve for overflow: scroll; not supported yet */
	/* Ugh!: need another AWS I/F? */
	self->fOverflowVScrollBarWidth = 0;
	self->fOverflowHScrollBarHeight = 0;
}

void
TPageLayout_GetPaneGeometryX(TPageLayout *self, slim_int *out_viewport_width, slim_int *out_viewport_height,
							slim_int *out_rootblock_width, slim_int *out_rootblock_height,
							slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height, slim_bool in_init_clmn_w)
{
	TBrowserPane_AWSGetPaneGeometry(self->fPane, out_viewport_width, out_viewport_height);
	if (self->fPane->fBrowserWindow->fAWSInterface->fGetPaneVirtualGeometryProc != slim_nil
		&& TBrowserPane_VirtualCanvasIsEnabled(self->fPane)) {
		TBrowserPane_AWSGetPaneVirtualGeometry(self->fPane, out_rootblock_width, out_rootblock_height);
	} else {
		*out_rootblock_width = *out_viewport_width;
		*out_rootblock_height = *out_viewport_height;
	}

	TBrowserPane_AWSGetPaneScrollBarSize(self->fPane, out_vscrollbar_width, out_hscrollbar_height);
	if (TPageLayout_NeedIgnoreVScrollBar(self))
		*out_vscrollbar_width = 0;
	if (TPageLayout_NeedIgnoreHScrollBar(self))
		*out_hscrollbar_height = 0;

	if (TPageLayout_ScrollingY(self) == SLIM_LAYOUT_SCROLLING_Y_AUTO) {
		if (!(self->fFlag & SLIM_LAYOUT_HAS_V_SCROLL)) {
			*out_viewport_width -= *out_vscrollbar_width;
			if (*out_viewport_width < 0)
				*out_viewport_width = 0;
			*out_rootblock_width -= *out_vscrollbar_width;
			if (*out_rootblock_width < 0)
				*out_rootblock_width = 0;
		}
	}
	if (TPageLayout_ScrollingX(self) == SLIM_LAYOUT_SCROLLING_X_AUTO) {
		if (!(self->fFlag & SLIM_LAYOUT_HAS_H_SCROLL)) {
			*out_viewport_height -= *out_hscrollbar_height;
			if (*out_viewport_height < 0)
				*out_viewport_height = 0;
			*out_rootblock_height -= *out_hscrollbar_height;
			if (*out_rootblock_height < 0)
				*out_rootblock_height = 0;
		}
	}
	TPageLayout_SetOverflowScrollBarSize(self);
	if (in_init_clmn_w)
		TPageLayout_InitColumnRenderingAvailWidth(self);
}

void
TPageLayout_InitDocumentSize(TPageLayout *self)
{
	self->fDocumentWidth = self->fRootBlockWidth;
	self->fDocumentHeight = 0;
	self->fFlag |= SLIM_LAYOUT_NEED_NOTIFY_DOCSIZE;
}

slim_bool
TPageLayout_Start(TPageLayout *self)
{
	TBrowserWindow *window;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	TPageLayout_GetPaneGeometry(self, &self->fViewPortWidth, &self->fViewPortHeight,
		&self->fRootBlockWidth, &self->fRootBlockHeight,
		&self->fVScrollBarWidth, &self->fHScrollBarHeight);
	self->fDisplayLeft = self->fDisplayTop = 0;
	TPageLayout_InitDocumentSize(self);
	TPageLayout_InitCanvasStyle(self);
	if (!TPageEditor_Start(&self->fPageEditor)) {
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		return slim_false;
	}
	self->fFlag |= SLIM_LAYOUT_STARTED;
	self->fFixedPosLayers = self->fFixedPosBGImages = 0;
	TRect_SetXYWH(&self->fDrawRect, 0, 0, 0, 0);
	TRect_SetXYWH(&self->fClipRect, 0, 0, 0, 0);
	window = self->fPane->fBrowserWindow;
	if (TBrowserWindow_TransparentRootPane(window)
		&& self->fPane == TBrowserWindow_RootPane(self->fPane->fBrowserWindow)) {
		self->fFlag |= SLIM_LAYOUT_TRANSPARENT_CANVAS;
	} else {
		self->fFlag &= ~SLIM_LAYOUT_TRANSPARENT_CANVAS;
	}
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	return slim_true;
}

void
TPageLayout_Tidy(TPageLayout *self)
{
	if (!(self->fFlag & SLIM_LAYOUT_STARTED))
		return;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	if (self->fPane->fPaneFlag & SLIM_PANE_IFRAMEROOT) {
		if (!self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce){
			TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_VSCROLL|SLIM_AWS_PANE_HSCROLL, slim_false);
		}
	} else {
		TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_VSCROLL|SLIM_AWS_PANE_HSCROLL, slim_false);
	}
#else
	TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_VSCROLL|SLIM_AWS_PANE_HSCROLL, slim_false);
#endif
#else
	TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_VSCROLL|SLIM_AWS_PANE_HSCROLL, slim_false);
#endif
	TPageEditor_Tidy(&self->fPageEditor);
	self->fFlag = self->fFlag & SLIM_LAYOUT_SCROLLING_MASK;
	TPageLayout_InitCanvasStyle(self);
	self->fDocumentWidth = self->fDocumentHeight = 0;
	self->fFixedPosLayers = self->fFixedPosBGImages = 0;
	self->fTrackingFocusTarget = slim_pix_nil;
}

slim_pix
TPageLayout_StartBodyX(TPageLayout *self, slim_int in_overflow_x, slim_int in_overflow_y)
{
	TRect r;
	slim_int scrolling;

	if ((self->fPane == self->fPane->fBrowserWindow->fRootPane) && !SLIM_LAYOUT_CONFIG_ROOTPANE_SCROLL) {
		TPageLayout_SetScrollingX(self, SLIM_LAYOUT_SCROLLING_X_NO);
		TPageLayout_SetScrollingY(self, SLIM_LAYOUT_SCROLLING_Y_NO);
	}

	switch (in_overflow_x) {
	case SLIM_STYLE_ENUM_SCROLL:
		TPageLayout_SetScrollingXOnce(self, SLIM_LAYOUT_SCROLLING_X_ONCE_YES);
		break;
	case SLIM_STYLE_ENUM_HIDDEN:
		TPageLayout_SetScrollingXOnce(self, SLIM_LAYOUT_SCROLLING_X_ONCE_NO);
		break;
	case SLIM_STYLE_ENUM_AUTO:
		TPageLayout_SetScrollingXOnce(self, SLIM_LAYOUT_SCROLLING_X_ONCE_AUTO);
		break;
	case SLIM_STYLE_ENUM_VISIBLE:
	default:
		TPageLayout_SetScrollingXOnce(self, SLIM_LAYOUT_SCROLLING_X_ONCE_ASIS);
		break;
	}
	switch (in_overflow_y) {
	case SLIM_STYLE_ENUM_SCROLL:
		TPageLayout_SetScrollingYOnce(self, SLIM_LAYOUT_SCROLLING_Y_ONCE_YES);
		break;
	case SLIM_STYLE_ENUM_HIDDEN:
		TPageLayout_SetScrollingYOnce(self, SLIM_LAYOUT_SCROLLING_Y_ONCE_NO);
		break;
	case SLIM_STYLE_ENUM_AUTO:
		TPageLayout_SetScrollingYOnce(self, SLIM_LAYOUT_SCROLLING_Y_ONCE_AUTO);
		break;
	case SLIM_STYLE_ENUM_VISIBLE:
	default:
		TPageLayout_SetScrollingYOnce(self, SLIM_LAYOUT_SCROLLING_Y_ONCE_ASIS);
		break;
	}

	scrolling = TPageLayout_ScrollingX(self);
	if (scrolling == SLIM_LAYOUT_SCROLLING_X_YES) {
		TPageLayout_ShowPaneScroll(self, SLIM_AWS_PANE_HSCROLL);
		self->fFlag |= SLIM_LAYOUT_HAS_H_SCROLL;
	} else {
		if (self->fFlag & SLIM_LAYOUT_HAS_H_SCROLL) {
			TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_HSCROLL, slim_false);
		}
		self->fFlag &= ~SLIM_LAYOUT_HAS_H_SCROLL;
	}
	scrolling = TPageLayout_ScrollingY(self);
	if (scrolling == SLIM_LAYOUT_SCROLLING_Y_YES) {
		TPageLayout_ShowPaneScroll(self, SLIM_AWS_PANE_VSCROLL);
		self->fFlag |= SLIM_LAYOUT_HAS_V_SCROLL;
	} else {
		if (self->fFlag & SLIM_LAYOUT_HAS_V_SCROLL) {
			TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_VSCROLL, slim_false);
		}
		self->fFlag &= ~SLIM_LAYOUT_HAS_V_SCROLL;
	}

	TPageLayout_GetPaneGeometry(self, &self->fViewPortWidth, &self->fViewPortHeight,
		&self->fRootBlockWidth, &self->fRootBlockHeight,
		&self->fVScrollBarWidth, &self->fHScrollBarHeight);
	TRect_SetXYWH(&r, 0, 0, TPageLayout_ContentWidth(self), TPageLayout_ContentHeight(self));
	TPageLayout_NotifyInvalidate(self, &r, slim_true /* scroll */, slim_false /* not flush */);
	return slim_pix_nil;
}

slim_int
TPageLayout_Progress(TPageLayout *self)
{
	slim_int poll;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	if (self->fFlag & SLIM_LAYOUT_STARTED) {
		SLIM_LOG_FUNCENTER(TPageEditor, FormatAppendedProgress, &self->fPageEditor, (""));
		poll = TPageEditor_FormatAppendedProgress(&self->fPageEditor);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));

		if (poll & SLIM_POLL_DONEBIT) {
			self->fFlag &= ~SLIM_LAYOUT_EDITORFORMAT_BUSY;
			/* If already focused by user, ignore PendingFocus */
			if (poll == SLIM_POLL_DONE && !(self->fFlag & SLIM_LAYOUT_PENDINGFOCUS_DONE)) {
				if (self->fPane->fLastFocusedEventTarget != slim_pix_nil ||
					self->fPane->fFocusedEventTarget != slim_pix_nil ||
					TPageLayout_CheckPendingFocus(self)) {
					self->fFlag |= SLIM_LAYOUT_PENDINGFOCUS_DONE;
					if (self->fFlag & SLIM_LAYOUT_EDITORFORMAT_BUSY) {
						/* onfocus event handler may request reformatting */
						poll = SLIM_POLL_CONTINUE;
					}
				} else {
					poll = SLIM_POLL_CONTINUE;
				}
			}
		} else {
			self->fFlag |= SLIM_LAYOUT_EDITORFORMAT_BUSY;
		}
	} else {
		poll = SLIM_POLL_DONE;
		self->fFlag &= ~SLIM_LAYOUT_EDITORFORMAT_BUSY;
	}

	if (poll & SLIM_POLL_DONEBIT) {
		TPageDepot_SyncEventTargetRect(&self->fPane->fPageDepot);
		self->fTrackingFocusTarget = slim_pix_nil;
	}

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	return poll;
}

void
TPageLayout_Draw(TPageLayout *self, TRect *in_clip, TAWSDrawContext in_aws_dc)
{
}

void
TPageLayout_OnPaint(TPageLayout *self, TAWSDrawContext in_aws_dc, TRect *in_r)
{
	TRect r;
#ifdef SLIM_CONFIG_DEBUG
	slim_int t;
#endif
#ifdef SLIM_CONFIG_USE_PLATE
	TBrowserPane *selected_brpane;
	TPLPlate pane;
#endif
	if (in_r && TRect_IsEmpty(in_r))
		return;

#ifdef SLIM_CONFIG_USE_PLATE
	pane = TBrowserPane_AWSPane(self->fPane);
	if (in_r == slim_nil) { /* If in_r == slim_nil, drawing rect is all viewing region. */
		TPLPlate_GetBoundRect(pane, &r);
	} else {
		TRect_SetRect(&r, in_r);
	}

	/*
	 * If use the plate, the application layer doesn't recognaize the Hovers(scrollbar, border, dropdwonlist etc.) state.
	 * It is necessary to draw in the Hovers when drawing in the area including the Hovers.
	 */
	TPLPane_SetHoversDirty(pane, &r);
	
	if (self->fPane == self->fPane->fBrowserWindow->fRootPane){
		selected_brpane = TBrowserWindow_SelectedPane(self->fPane->fBrowserWindow);
		if (selected_brpane){
			TBrowser_PanePaint(self->fPane->fBrowserWindow->fApp, selected_brpane, in_aws_dc, &r);
			return;
		}
	}
	if (TBrowserPane_IsFrameSet(self->fPane)){
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
		if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce){
			if (self->fPane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE){
 				TPLPane_PaintFrameSet(pane, in_aws_dc, &r);
			}
		} else {
			TPLPane_PaintFrameSet(pane, in_aws_dc, &r);
		}
#else
		TPLPane_PaintFrameSet(pane, in_aws_dc, &r);
#endif
#else
		TPLPane_PaintFrameSet(pane, in_aws_dc, &r);
#endif
		goto escape;
	}
#endif
#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount();
#endif
	if (self->fPageEditor.fContextRoot == slim_pix_nil){
		TPageLayout_ContentRect(self, &r);
		TRect_SetRect(&self->fClipRect, in_r ? in_r : &r);

		
#ifndef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
		if (self->fCanvasBackgroundColor != SLIM_COLOR_TRANSPARENT) {
			TBrowserPane_AWSFillRect(self->fPane, in_aws_dc, &r, SLIM_COLOR_WHITE);
		}
#endif
		
#ifdef ASE_SLIM_CONFIG_SUPPORT_ALPHA_PEER
#ifdef STB_PATCHES_183
			TBrowserPane_AWSFillRect(self->fPane, in_aws_dc, &r, SLIM_COLOR_TRANSPARENT ); 
#else
				TBrowserPane_AWSFillRect(self->fPane, in_aws_dc, &r, SLIM_COLOR_TRANSPARENT|0x00FFFFFF);
#endif
#endif
		
		TRect_SetRect(&self->fClipRect, &r);
	} else if (in_r) {
	
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE 
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
		if (!(self->fPageEditor.fEditorFlag & SLIM_EDITOR_DRAW_DELAYED))
		
		{
			if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce)
			{
			     if (self->fPane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE)
				 	TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, in_r);
            }
            else
            {
				TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, in_r);
            }			
		}
		
#else /* SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL */
		if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce)
		{
			if (self->fPane->fBrowserWindow->fWinState  == SLIM_BROWSER_WINSTATE_DOCDONE)
				TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, in_r);
		}
		else
			TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, in_r);
#endif /* SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL */
#else /*ifndef ASE_SLIM_CONFIG_USE_DRAWATONCE*/
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
			if (!(self->fPageEditor.fEditorFlag & SLIM_EDITOR_DRAW_DELAYED))
				TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, in_r);
#else
			TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, in_r);
#endif
	
#endif /*ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE*/

	} else {
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
		if (!(self->fPageEditor.fEditorFlag & SLIM_EDITOR_DRAW_DELAYED)){
			TPageLayout_ContentRect(self, &r);
			TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, &r);
		}
#else
		TPageLayout_ContentRect(self, &r);
		TPageEditor_DrawAll(&self->fPageEditor, in_aws_dc, &r);
#endif
	}
#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount() - t;
	if (self->fPane->fBrowserWindow->fApp->fDebugPaintMaxStayTime < t){
		self->fPane->fBrowserWindow->fApp->fDebugPaintMaxStayTime = t;
/*		SLIM_DP(("MaxStayTime [ Paint=%d ]", t));	*/
	}
#endif

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE_PATCH
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce){
			if (self->fPane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE){
 				TPLPane_DrawHover(pane, in_aws_dc);
			}
	} else {
		TPLPane_DrawHover(pane, in_aws_dc);
	}
#else
	TPLPane_DrawHover(pane, in_aws_dc);
#endif
#else
	TPLPane_DrawHover(pane, in_aws_dc);
#endif

escape:
	if (TPLPane_IsBottomPane(pane)) {
		TPL_DrawGlobalHover(TPLPlate_GetPL(pane), in_aws_dc);
	}
#endif
}

void
TPageLayout_NotifyInvalidate(TPageLayout *self, TRect *in_r, slim_bool in_scroll, slim_bool in_flush)
{
}

slim_bool
TPageLayout_ScrollToX(TPageLayout *self, slim_int in_x, slim_int in_y, slim_bool in_draw)
{
	slim_int dx, dy;

	if ((self->fFlag & SLIM_LAYOUT_STARTED) == 0)
		return slim_false;

	if ((self->fDisplayLeft == in_x) && (self->fDisplayTop == in_y)) {
		/* no scroll */
		return slim_false;
	}

	dx = in_x - self->fDisplayLeft;
	dy = in_y - self->fDisplayTop;
	return TPageLayout_ScrollByX(self, dx, dy, in_draw);
}

slim_bool
TPageLayout_BoundRectWithMargin(TPageLayout *self, slim_int in_margin, TRect *out_r)
{
	SLIM_ASSERT(in_margin >= 0);
	if (in_margin != SLIM_INT_MAX) {
		if (!TBrowserPane_WindowViewRect(self->fPane, out_r))
			return slim_false;

		TRect_Inset(out_r, -in_margin, -in_margin);
	} else {
		TRect_SetXYWH(out_r, -self->fDisplayLeft, -self->fDisplayTop, self->fDocumentWidth, self->fDocumentHeight);
	}
	return slim_true;
}

void
PageLayout_CalcScrolledPosition(TRect *in_r, slim_int in_dx, slim_int in_dy,
								slim_int in_doc_width, slim_int in_doc_height)
{
	SLIM_ASSERT(in_r->fX >= 0);
	SLIM_ASSERT(in_r->fY >= 0);

	if (in_dx != 0) {
		if (in_dx > 0) {
			/* overflow check */
			/* self->fX + in_dx < SLIM_INT_MAX */
			if (SLIM_INT_MAX - in_dx > in_r->fX)
				in_r->fX += in_dx;
			else
				in_r->fX = SLIM_INT_MAX;
		} else {
			if (in_r->fX + in_dx > 0)
				in_r->fX += in_dx;
			else
				in_r->fX = 0;
		}
		if (in_r->fX > in_doc_width - in_r->fWidth)
			in_r->fX = in_doc_width - in_r->fWidth;
		if (in_r->fX < 0)
			in_r->fX = 0;
	}
	if (in_dy != 0) {
		if (in_dy > 0) {
			/* overflow check */
			/* self->fY + in_dy < SLIM_INT_MAX */
			if (SLIM_INT_MAX - in_dy > in_r->fY)
				in_r->fY += in_dy;
			else
				in_r->fY = SLIM_INT_MAX;
		} else {
			if (in_r->fY + in_dy > 0)
				in_r->fY += in_dy;
			else
				in_r->fY = 0;
		}
		if (in_r->fY > in_doc_height - in_r->fHeight)
			in_r->fY = in_doc_height - in_r->fHeight;
		if (in_r->fY < 0)
			in_r->fY = 0;
	}
}

void
TPageLayout_CalcScrolledPosition(TPageLayout *self, slim_int in_dx, slim_int in_dy,
								 slim_int *out_left, slim_int *out_top)
{
	TRect r;

	TRect_SetXYWH(&r, self->fDisplayLeft, self->fDisplayTop,
		TPageLayout_ContentWidth(self), TPageLayout_ContentHeight(self));
	PageLayout_CalcScrolledPosition(&r, in_dx, in_dy, self->fDocumentWidth, self->fDocumentHeight);
	*out_left = r.fX;
	*out_top = r.fY;
}

slim_bool
TPageLayout_ScrollByX(TPageLayout *self, slim_int in_dx, slim_int in_dy, slim_bool in_draw)
{
	TRect cont, r, update[4];
	slim_int top, left, n, i, lock_count;
	TAWSDrawContext aws_dc;

	if ((self->fFlag & SLIM_LAYOUT_STARTED) == 0)
		return slim_false;
	if ((self->fFlag & SLIM_LAYOUT_SCROLLING_X_MASK) == SLIM_LAYOUT_SCROLLING_X_NEVER)
		in_dx = 0;
	if ((self->fFlag & SLIM_LAYOUT_SCROLLING_Y_MASK) == SLIM_LAYOUT_SCROLLING_Y_NEVER)
		in_dy = 0;
	if (in_dx == 0 && in_dy == 0) {
		/* no scroll */
		return slim_false;
	}

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	TRect_SetXYWH(&cont, 0, 0, TPageLayout_ContentWidth(self), TPageLayout_ContentHeight(self));
	TPageLayout_CalcScrolledPosition(self, in_dx, in_dy, &left, &top);
	in_dx = left - self->fDisplayLeft;
	in_dy = top - self->fDisplayTop;
	if (in_dx == 0 && in_dy == 0) {
		/* no scroll */
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */		
		return slim_false;
	}

	lock_count = self->fPane->fUpdateLockCount;
	self->fPane->fUpdateLockCount = 0;
	TBrowserPane_AWSUpdatePane(self->fPane);
	self->fPane->fUpdateLockCount = lock_count;

	self->fDisplayLeft = left;
	self->fDisplayTop = top;
	
	TPageDepot_FireOnScroll(&self->fPane->fPageDepot, self->fPane);

	if (!in_draw) {
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		return slim_true;
	}

	if (self->fFixedPosLayers > 0 ||
 		self->fFixedPosBGImages > 0 ||
		SLIM_ABS(in_dy) >= cont.fHeight ||
		SLIM_ABS(in_dx) >= cont.fWidth  ||
		(self->fFlag & SLIM_LAYOUT_FIXEDPOS_REMOVED) ||
	    self->fPane->fBrowserWindow->fAWSInterface->fScrollPaneProc == slim_nil ||
		TPageLayout_CheckHideScroll(self)){
		TPageDepot_HideChildren(&self->fPane->fPageDepot);
		TPageLayout_AdjustVScroll(self, slim_true);
		TPageLayout_AdjustHScroll(self, slim_true);
		TPageEditor_Draw(&self->fPageEditor, slim_nil);
	}else{
		aws_dc = TBrowserPane_AWSGetDrawContext(self->fPane, &cont);
		if (!aws_dc) {
			TPageLayout_AdjustVScroll(self, slim_true);
			TPageLayout_AdjustHScroll(self, slim_true);
			TPageDepot_ScrollEmbedBy(&self->fPane->fPageDepot, in_dx, in_dy);
		} else {
			r = cont;
			TRect_Offset(&r, -in_dx, -in_dy);
			n = TRect_SubRect(&cont, &r, update);
			TBrowserPane_AWSSetClipRect(self->fPane, aws_dc, &cont);
			
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
			if (self->fPane->fBrowserWindow->fApp->fEnableDrawAtOnce){
				if (self->fPane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE){
#endif
			TBrowserPane_AWSScrollPane(self->fPane, aws_dc, &cont, -in_dx, -in_dy);

#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
				}
			}
			else
				TBrowserPane_AWSScrollPane(self->fPane, aws_dc, &cont, -in_dx, -in_dy);
#endif

			TBrowserPane_AWSReleaseDrawContext(self->fPane, aws_dc);

			TPageLayout_AdjustVScroll(self, slim_true);
			TPageLayout_AdjustHScroll(self, slim_true);
			for (i = 0; i < n; i++)
				TBrowserPane_AWSInvalRect(self->fPane, &update[i]);
			TPageDepot_ScrollEmbedBy(&self->fPane->fPageDepot, in_dx, in_dy);
 			TBrowserPane_AWSUpdatePane(self->fPane);
		}
	}
	TPageLayout_ScrollDone(self);
	
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */	

	return slim_true;
}

void
TPageLayout_DelayedScroll(TPageLayout *self, slim_int in_x, slim_int in_y, slim_bool in_to, slim_bool in_draw)
{
	if (!in_to) {
		/* by */
		in_x += self->fDisplayLeft;
		in_y += self->fDisplayTop;
	}

	if (in_x < 0) in_x = 0;
	if (in_y < 0) in_y = 0;

	TPageLayout_PendingScrollAndFocus(self, in_x, in_y, self->fPendingFocusIndex);
	TPageLayout_ResetDelayedScroll(self);
	TPageLayout_CheckDelayedScroll(self, in_draw);
}

void
TPageLayout_ScrollDone(TPageLayout *self)
{
	TBrowserPane *pane, *root;
	TBrowserPaneTraverse trav;
	slim_int dir;
	TRect r;

	root = self->fPane;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;

		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (pane->fPaneFlag & SLIM_PANE_STARTED) {
			if (dir == SLIM_DOWN) {
				if (TBrowserPane_WindowViewRect(pane, &r)) {
					TRect_Offset(&r, pane->fPageLayout.fDisplayLeft, pane->fPageLayout.fDisplayTop);
					TPageDepot_RestartBlinkTimer(&pane->fPageDepot, &r);
					TPageDepot_StartAllMarquee(&pane->fPageDepot, SLIM_PAGEMARQUEE_REASON_DRAW, &r);
					TBrowserPane_LoadImageOnDemand(pane, slim_pix_nil /* check all image inclusions */);
				} else {
					TRect_SetXYWH(&r, 0, 0, 0, 0);
					/* Needed to unschedule timer if it is not viewable */
					TPageDepot_RestartBlinkTimer(&pane->fPageDepot, &r);

					/* Needed to update marquee signal (but start no marquee) even if it is not viewable */
					TPageDepot_StartAllMarquee(&pane->fPageDepot, SLIM_PAGEMARQUEE_REASON_DRAW, &r);
				}
				/* Always to be executed */
				TBrowserPane_DeleteDispensableImage(pane,
					slim_pix_nil /* check all image inclusions */, slim_false);
			}
		}
	}
	root->fPageLayout.fFlag &= ~SLIM_LAYOUT_FIXEDPOS_REMOVED;
}

void
TPageLayout_ResetDelayedScroll(TPageLayout *self)
{
	if (self->fPendingDisplayTop != -1 ||
		(self->fPane->fContent && TContent_Fragment(self->fPane->fContent))) {
		self->fFlag |= SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
	} else {
		self->fFlag &= ~SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
	}
}

slim_bool
TPageLayout_GetPendingParams(TPageLayout *self, slim_int *out_x, slim_int *out_y, slim_int *out_index)
{
	if (self->fFlag & SLIM_LAYOUT_WAIT_DELAYEDSCROLL) {
		*out_x = self->fPendingDisplayLeft;
		*out_y = self->fPendingDisplayTop;
		*out_index = self->fPendingFocusIndex;
		return slim_true;
	} else {
		*out_x = self->fDisplayLeft;
		*out_y = self->fDisplayTop;
		*out_index = TPageDepot_GetFocusIndex(&self->fPane->fPageDepot);
		if (*out_index == -1 && !(self->fFlag & SLIM_LAYOUT_PENDINGFOCUS_DONE))
			*out_index = self->fPendingFocusIndex;
		return slim_false;
	}
}

void
TPageLayout_GetTrackingParams(TPageLayout *self, slim_int *out_x, slim_int *out_y, slim_int *out_offset)
{
	if (self->fTrackingFocusOffset >= 0) {
		*out_x = self->fTrackingDisplayLeft;
		*out_y = self->fTrackingDisplayTop;
		*out_offset = self->fTrackingFocusOffset;
	} else {
		slim_int target_from, target_to, img_from, img_to;
		slim_pix target_pix;

		if (self->fPane->fFocusedEventTarget != slim_pix_nil) {
			target_pix = self->fPane->fFocusedEventTarget;
		} else if (self->fTrackingFocusTarget != slim_pix_nil) {
			target_pix = self->fTrackingFocusTarget;
		} else {
			target_pix = self->fPane->fLastFocusedEventTarget;	/* Ugh!: */
		}
		if (target_pix == self->fTrackingFocusTarget) {
			*out_x = self->fTrackingDisplayLeft;
			*out_y = self->fTrackingDisplayTop;
		} else {
			*out_x = self->fDisplayLeft;
			*out_y = self->fDisplayTop;
		}
		*out_offset = -1;
		if (target_pix != slim_pix_nil) {
			TPageDepot_FocusedEventTargetOffset(&self->fPane->fPageDepot,
				target_pix, &target_from, &target_to, &img_from, &img_to);
			if (target_from == target_to && target_from >= 0 && img_from < 0 && img_to < 0) {
				*out_offset = target_from;
			}
		}
	}
}

void
TPageLayout_PendingScrollAndFocus(TPageLayout *self, slim_int in_x, slim_int in_y, slim_int in_index)
{
	self->fPendingDisplayLeft = in_x;
	self->fPendingDisplayTop = in_y;
	self->fPendingFocusIndex = in_index;
}

void
TPageLayout_TrackingTarget(TPageLayout *self, slim_int in_x, slim_int in_y, slim_int in_offset)
{
	self->fTrackingDisplayLeft = in_x;
	self->fTrackingDisplayTop = in_y;
	self->fTrackingFocusOffset = in_offset;
	self->fTrackingFocusTarget = slim_pix_nil;
}

void
TPageLayout_CalcScrollAmountX(TPageLayout *self, TRect *in_r, TRect *in_base_r, slim_int *out_dx, slim_int *out_dy)
{
	slim_int x, y, diff1, diff2;

	/* vertical scroll amount */
	diff1 = in_base_r->fY - in_r->fY;
	diff2 = (in_base_r->fHeight + in_base_r->fY) - (in_r->fHeight + in_r->fY);
	if(diff1 > 0 && diff2 > 0){
		/* in_r is above in_base_r */
		y = SLIM_MIN(diff1, diff2);
	}else if(diff1 < 0 && diff2 < 0){
		/* in_r is below in_base_r */
		y = SLIM_MAX(diff1, diff2);
	}else{
		/* in_r/in_base_r is included in in_base_r/in_r */
		y = 0;
	}

	/* horizontal scroll amount */
	diff1 = in_base_r->fX - in_r->fX;
	diff2 = (in_base_r->fWidth + in_base_r->fX) - (in_r->fWidth + in_r->fX);
	if(diff1 > 0 && diff2 > 0){
		/* in_r is on the left of in_base_r */
		x = SLIM_MIN(diff1, diff2);
	}else if(diff1 < 0 && diff2 < 0){
		/* in_r is on the right of in_base_r */
		x = SLIM_MAX(diff1, diff2);
	}else{
		/* in_r/in_base_r is included in in_base_r/in_r */
		x = 0;
	}

	*out_dx = -x;
	*out_dy = -y;
}

void
TPageLayout_CalcScrollAmountToRect(TPageLayout *self, TRect *in_r, slim_int *out_dx, slim_int *out_dy)
{
	TRect vr;

	TBrowserPane_WindowViewRect(self->fPane, &vr);
	TRect_Offset(&vr, self->fDisplayLeft, self->fDisplayTop);
	TPageLayout_CalcScrollAmountX(self, in_r, &vr, out_dx, out_dy);
}

slim_bool
TPageLayout_ScrollToRect(TPageLayout *self, TRect *in_r)
{
	slim_int dx, dy;

	TPageLayout_CalcScrollAmountToRect(self, in_r, &dx, &dy);
	return TPageLayout_ScrollBy(self, dx, dy);
}

slim_bool
TPageLayout_CalcTrackingScrollAmount(TPageLayout *self, TRect *in_r, slim_int *out_dx, slim_int *out_dy)
{
	TRect view_r, doc_r;
	slim_int max_left, max_top, dx, dy;

	TRect_SetXYWH(&doc_r, 0, 0, self->fDocumentWidth, self->fDocumentHeight);
	if (!TRect_IntersectRect(in_r, &doc_r, slim_nil))
		return slim_false;

	TRect_SetXYWH(&view_r, self->fTrackingDisplayLeft, self->fTrackingDisplayTop,
		TPageLayout_ViewPortWidth(self), TPageLayout_ViewPortHeight(self));
	max_left = self->fDocumentWidth - TPageLayout_ContentWidth(self);
	max_top = self->fDocumentHeight - TPageLayout_ContentHeight(self);
	if (max_left < 0)
		max_left = 0;
	if (max_top < 0)
		max_top = 0;
	if (view_r.fX > max_left)
		view_r.fX = max_left;
	if (view_r.fY > max_top)
		view_r.fY = max_top;
	TPageLayout_CalcScrollAmountX(self, in_r, &view_r, &dx, &dy);
	*out_dx = view_r.fX + dx - self->fDisplayLeft;
	*out_dy = view_r.fY + dy - self->fDisplayTop;
	return slim_true;
}

void
TPageLayout_NotifyFrameSizeChanged(TPageLayout *self)
{
	slim_int w, h;

	if ((self->fPane->fPaneFlag & SLIM_PANE_IFRAMEROOT) == SLIM_FLAG_NONE
		|| self->fPane->fPageFramePix == slim_pix_nil
		|| TBrowserWindow_SelectedPane(self->fPane->fBrowserWindow) == self->fPane)
		return;

	w = self->fDocumentWidth;	/* Ugh!: in-frame border */
	switch (self->fFlag & SLIM_LAYOUT_SCROLLING_Y_MASK) {
	case SLIM_LAYOUT_SCROLLING_Y_YES:
	case SLIM_LAYOUT_SCROLLING_Y_AUTO:
		w += self->fVScrollBarWidth;
		break;
	default:
		break;
	}

	h = self->fDocumentHeight;	/* Ugh!: in-frame border */
	switch (self->fFlag & SLIM_LAYOUT_SCROLLING_X_MASK) {
	case SLIM_LAYOUT_SCROLLING_X_YES:
	case SLIM_LAYOUT_SCROLLING_X_AUTO:
		h += self->fHScrollBarHeight;
		break;
	default:
		break;
	}

	TPageDepot_NotifyFrameSizeChanged(&self->fPane->fParent->fPageDepot,
		self->fPane->fPageFramePix, w, h);
}

void
TPageLayout_Resize(TPageLayout *self)
{
	TEditorFormatState format_state;
	TPageDepot *depot;
	TPageEditor *editor;
	TPageInclusion *inclusion;
	TPageInclusion_Image *image_incl;
	slim_int prev_view_w, prev_view_h, prev_root_w, prev_root_h;
	slim_int prev_max_w, prev_max_h, max_w, max_h, prev_clmn_w, clmn_w;
	slim_int aws_scroll_flag;
	slim_pix incl_pix;

	if ((self->fFlag & SLIM_LAYOUT_STARTED) == 0)
		return;

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	if ((self->fPane->fPaneFlag & (SLIM_PANE_FRAMESET_ROOT|SLIM_PANE_FRAMESET_NEST)) != 0) {
		TPageLayout_GetPaneGeometry(self, &self->fViewPortWidth, &self->fViewPortHeight,
			&self->fRootBlockWidth, &self->fRootBlockHeight,
			&self->fVScrollBarWidth, &self->fHScrollBarHeight);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		return;
	}

	/* pane is resized, re-format */
	depot = &self->fPane->fPageDepot;
	editor = &self->fPageEditor;

	prev_view_w = self->fViewPortWidth;
	prev_view_h = self->fViewPortHeight;
	prev_root_w = self->fRootBlockWidth;
	prev_root_h = self->fRootBlockHeight;
	prev_clmn_w = TPageLayout_ColumnRenderingAvailWidth(self);
	TPageDepot_MaxImageWidthHeight(depot, &prev_max_w, &prev_max_h);

	aws_scroll_flag = SLIM_FLAG_NONE;
	if (TPageLayout_ScrollingX(self) == SLIM_LAYOUT_SCROLLING_X_AUTO) {
		aws_scroll_flag |= SLIM_AWS_PANE_HSCROLL;
		self->fFlag &= ~SLIM_LAYOUT_HAS_H_SCROLL;
	}
	if (TPageLayout_ScrollingY(self) == SLIM_LAYOUT_SCROLLING_Y_AUTO) {
		aws_scroll_flag |= SLIM_AWS_PANE_VSCROLL;
		self->fFlag &= ~SLIM_LAYOUT_HAS_V_SCROLL;
	}
	if (aws_scroll_flag != SLIM_FLAG_NONE) {
		TBrowserPane_AWSShowPaneScroll(self->fPane, aws_scroll_flag, slim_false);
	}
	TPageLayout_GetPaneGeometry(self, &self->fViewPortWidth, &self->fViewPortHeight,
		&self->fRootBlockWidth, &self->fRootBlockHeight,
		&self->fVScrollBarWidth, &self->fHScrollBarHeight);
	TPageLayout_InitDocumentSize(self);

	if (TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED)) {
		TPageDepot_MaxImageWidthHeight(depot, &max_w, &max_h);
		if (max_w > prev_max_w || max_h > prev_max_h) {
			/* image re-decoding may be required */
			incl_pix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
			while (incl_pix) {
				inclusion = TPageDepot_LocateItem(depot, incl_pix);
				if (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
					image_incl = (TPageInclusion_Image *)inclusion;
					image_incl->fFlag &= ~SLIM_IMAGEINC_DECODEDSIZEAVAIL;
				}
				TPageDepot_UnlocateItem(depot, incl_pix);
				incl_pix = TPageDepot_NextItem(depot, incl_pix);
			}
		}
	}

	if (!TPageDepot_RequestReformatFrames(depot, (prev_root_w != self->fRootBlockWidth))) {
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
		slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
		return;
	}

	if (TBrowserPane_ColumnRendering(editor->fPane)) {
		clmn_w = TPageLayout_ColumnRenderingAvailWidth(editor->fPageLayout);
		if (prev_clmn_w == clmn_w) {
			editor->fColumnRenderingResizedWidth = -1;
		} else {
			editor->fColumnRenderingResizedWidth = SLIM_MIN(prev_clmn_w, clmn_w);
		}
	} else {
		editor->fColumnRenderingResizedWidth = -1;
	}
	format_state.fMode = SLIM_EDITOR_FORMAT_RESIZED;
	SLIM_D(format_state.fDebugFormatCount = format_state.fDebugSkipCount = 0);
	if (editor->fClass->fFlag & SLIM_EDITOR_FLAG_DISABLE_SKIP_REFORMAT) {
		editor->fEditorFlag |= SLIM_EDITOR_DISABLE_SKIP_REFORMAT;
	} else {
		if (prev_root_w == self->fRootBlockWidth && prev_root_h == self->fRootBlockHeight && editor->fColumnRenderingResizedWidth == -1) {
			if (self->fFixedPosLayers == 0 ||
				(prev_view_w == self->fViewPortWidth && prev_view_h == self->fViewPortHeight)) {
				if (editor->fContextRoot == slim_pix_nil) {
					TPageLayout_NotifyFrameSizeChanged(self);
				} else {
					TBrowserPane_CompleteDeselectIFrame(self->fPane, slim_pix_nil);
					TPageEditor_UpdateDocumentSize(editor);
					TPageEditor_AdjustDisplayPosition(editor, self->fDisplayLeft, self->fDisplayTop);
					if (!(self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)) {
						TPageDepot_MarkEventTargetListAsDirty(depot);
						TPageDepot_CollectBlinkerRect(depot);
						TPageDepot_ClearAllMarqueeSignal(depot);
						TPageLayout_CheckDelayedScroll(self, slim_false);
						TPageDepot_HideChildren(depot);
						TPageLayout_AdjustVScroll(self, slim_true);
						TPageLayout_AdjustHScroll(self, slim_true);
						TPageEditor_Draw(editor, slim_nil);
						TPageLayout_ScrollDone(self);
					}
				}
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
				slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
				return;
			}
		}
		editor->fEditorFlag &= ~SLIM_EDITOR_DISABLE_SKIP_REFORMAT;
	}

	TPageEditor_FormatAll(editor, &format_state);
	
	editor->fColumnRenderingResizedWidth = -1;
#if 0
	SLIM_DP(("%4d/%4d", format_state.fDebugSkipCount, format_state.fDebugSkipCount + format_state.fDebugFormatCount));
#endif

#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
}

void
TPageLayout_NotifyUIEvent(TPageLayout *self, TAWSEvent *in_event)
{
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_LAYOUTENGINE);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	TBrowserPane_LockUpdate(self->fPane);
	TPageEditor_NotifyUIEvent(&self->fPageEditor, in_event);
	TBrowserPane_UnlockUpdate(self->fPane);
	TBrowserPane_AWSUpdatePane(self->fPane);
#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
}

static void
TPageLayout_AdjustVScrollX(TPageLayout *self, slim_bool in_allow_hide)
{
	if (self->fDocumentHeight > TPageLayout_ContentHeight(self)) {
		if (TPageLayout_ScrollingY(self) != SLIM_LAYOUT_SCROLLING_Y_NO) {
			TPageLayout_ShowPaneScroll(self, SLIM_AWS_PANE_VSCROLL);
			self->fFlag |= SLIM_LAYOUT_HAS_V_SCROLL;
		}
	} else {
		if (in_allow_hide && TPageLayout_ScrollingY(self) != SLIM_LAYOUT_SCROLLING_Y_YES) {
			TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_VSCROLL, slim_false);
			self->fFlag &= ~SLIM_LAYOUT_HAS_V_SCROLL;
		}
	}
	if (!(self->fFlag & SLIM_LAYOUT_HAS_V_SCROLL))
		return;
	if (!TPageLayout_NeedIgnoreVScrollBar(self)) {
		TBrowserPane_AWSSetPaneScrollPos(self->fPane, SLIM_AWS_PANE_VSCROLL, self->fDisplayTop,
			TPageLayout_ContentHeight(self), self->fDocumentHeight);
	}
}

static void
TPageLayout_AdjustHScrollX(TPageLayout *self, slim_bool in_allow_hide)
{
	if (self->fDocumentWidth > TPageLayout_ContentWidth(self)) {
		if (TPageLayout_ScrollingX(self) != SLIM_LAYOUT_SCROLLING_X_NO) {
			TPageLayout_ShowPaneScroll(self, SLIM_AWS_PANE_HSCROLL);
			self->fFlag |= SLIM_LAYOUT_HAS_H_SCROLL;
		}
	} else {
		if (in_allow_hide && TPageLayout_ScrollingX(self) != SLIM_LAYOUT_SCROLLING_X_YES) {
			TBrowserPane_AWSShowPaneScroll(self->fPane, SLIM_AWS_PANE_HSCROLL, slim_false);
			self->fFlag &= ~SLIM_LAYOUT_HAS_H_SCROLL;
		}
	}
	if (!(self->fFlag & SLIM_LAYOUT_HAS_H_SCROLL))
		return;
	if (!TPageLayout_NeedIgnoreHScrollBar(self)) {
		TBrowserPane_AWSSetPaneScrollPos(self->fPane, SLIM_AWS_PANE_HSCROLL, self->fDisplayLeft,
			TPageLayout_ContentWidth(self), self->fDocumentWidth);
	}
}

void
TPageLayout_AdjustVScroll(TPageLayout *self, slim_bool in_allow_hide)
{
	slim_int oldflag;

	oldflag = self->fFlag;
	TPageLayout_AdjustVScrollX(self, in_allow_hide);
	if ((oldflag ^ self->fFlag) & SLIM_LAYOUT_HAS_V_SCROLL) {
		oldflag = self->fFlag;
		TPageLayout_AdjustHScrollX(self, in_allow_hide);
		if ((oldflag ^ self->fFlag) & SLIM_LAYOUT_HAS_H_SCROLL)
			TPageLayout_AdjustVScrollX(self, in_allow_hide);
	}
}

void
TPageLayout_AdjustHScroll(TPageLayout *self, slim_bool in_allow_hide)
{
	slim_int oldflag;

	oldflag = self->fFlag;
	TPageLayout_AdjustHScrollX(self, in_allow_hide);
	if ((oldflag ^ self->fFlag) & SLIM_LAYOUT_HAS_H_SCROLL) {
		oldflag = self->fFlag;
		TPageLayout_AdjustVScrollX(self, in_allow_hide);
		if ((oldflag ^ self->fFlag) & SLIM_LAYOUT_HAS_V_SCROLL)
			TPageLayout_AdjustHScrollX(self, in_allow_hide);
	}
}

slim_bool
TPageLayout_CheckHideScroll(TPageLayout *self)
{
	slim_int scrolling;

	scrolling = TPageLayout_ScrollingY(self);
	if (scrolling != SLIM_LAYOUT_SCROLLING_Y_YES && (self->fFlag & SLIM_LAYOUT_HAS_V_SCROLL)) {
		if (scrolling != SLIM_LAYOUT_SCROLLING_Y_AUTO ||
			self->fDocumentHeight <= TPageLayout_ContentHeight(self))
		return slim_true;
	}
	scrolling = TPageLayout_ScrollingX(self);
	if (scrolling != SLIM_LAYOUT_SCROLLING_X_YES && (self->fFlag & SLIM_LAYOUT_HAS_H_SCROLL)) {
		if (scrolling != SLIM_LAYOUT_SCROLLING_X_AUTO ||
			self->fDocumentWidth <= TPageLayout_ContentWidth(self))
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TPageLayout_ScrollToNamedItem(TPageLayout *self, slim_bool *out_done, slim_pix *out_target, slim_bool in_draw)
{
	TPageOutline *outline;
	TOutlineItem_Element *ol_item;
	TPageEditor *editor;
	slim_int len, y, rdx, rdy, dummy;
	slim_pix list_pix, info_pix, outline_pix = slim_pix_nil;
	slim_pix box_pix, para_pix, element_pix, block_pix, line_pix;
	TPageDepot *depot;
	TString fragment, tmp_str;
	TEditorItem_OpenInline *open_inline;
	TEditorItem *item;
	TEditorItem_Paragraph *para;
	TEditorItem_Line *line;
	TEditorItem_Element *element;
	TRect r;
	slim_bool fixed;
	TStringFormatCookie format;
	slim_bool ok, scrolled;
	slim_split_ss ss;
	slim_char *s;

	if (out_done != slim_nil)
		*out_done = slim_false;
	if ((self->fFlag & SLIM_LAYOUT_STARTED) == SLIM_FLAG_NONE)
		return slim_false;
	if (self->fPane->fContent == slim_nil)
		return slim_false;
	editor = &self->fPageEditor;
	if ((editor->fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE) == SLIM_FLAG_NONE)
		return slim_false;
	depot = &self->fPane->fPageDepot;

	if (TContent_Fragment(self->fPane->fContent) == slim_nil)
		return slim_false;

	fragment = TContent_MakeUnescapedFragment(self->fPane->fContent);
	if (fragment == slim_nil)
		return slim_false; /* Ugh!: no memory */

	tmp_str = String_NewSS(slim_nil, 0);
	if (tmp_str == slim_nil) {
		TString_Delete(fragment);
		return slim_false;
	}
	TString_ContinueFormat(tmp_str, &format, 0);
	s = TString_Lock(fragment);
	len = slim_strlen(s);
	SLIM_SPLIT_SS_SET(ss, s, len);
	SLIM_ASSERT(ss.len > 0 && ss.s[0] == SLIM_C('#'));
	SLIM_SS_INC(ss.s, ss.len);
	ok = TString_FormatConvertedSS(tmp_str, &format, ss.s, ss.len, TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(depot)), TContent_FragmentCharSet(self->fPane->fContent), slim_nil);
	TString_Unlock(fragment);
	TString_EndFormat(tmp_str, &format);

	TString_Delete(fragment);

	if (!ok) {
		TString_Delete(tmp_str);
		return slim_false;
	}

	outline = TPageDepot_PageOutline(depot);
	s = TString_Locate(tmp_str);
	len = slim_strlen(s);
	SLIM_SPLIT_SS_SET(ss, s, len);
	list_pix = TPageOutline_FindNamedElemCSListBySS(outline, &ss);
	if (list_pix == slim_pix_nil) {
		info_pix = slim_pix_nil;
	} else {
		info_pix = TPageOutline_FindGroupedElemInfo(outline, list_pix, slim_true,
			slim_pix_nil, SLIM_OLGREL_SRC_ID|SLIM_OLGREL_SRC_NAME, SLIM_MLAT_EXFLAG_DESTANCHOR,
			&outline_pix);
	}
	TString_Unlocate(tmp_str);
	TString_Delete(tmp_str);
	if (info_pix == slim_pix_nil) {
		/* if not found, go to top of the page */
		if (out_done != slim_nil)
			*out_done = slim_true;
		if (self->fDisplayTop != 0 || self->fDisplayLeft != 0) {
			TPageLayout_ScrollToX(self, 0, 0, in_draw);
			return slim_true;
		}
		return slim_false;
	}
	SLIM_ASSERT(outline_pix != slim_pix_nil);
	ol_item = TPageOutline_LocateItem(outline, outline_pix);
	element_pix = ol_item->fEditorElement;
	TPageOutline_UnlocateItem(outline, outline_pix);

	if (element_pix == slim_pix_nil) {
		box_pix = slim_pix_nil;
	} else {
		box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
	}
	if (box_pix == slim_pix_nil) {
		if (out_done != slim_nil)
			*out_done = slim_true;
		return slim_false;
	}
	y = SLIM_INT_MIN;
	fixed = slim_false;
	item = TPageEditor_LocateItem(editor, box_pix);
	block_pix = box_pix;
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_INLINE:
		if (item->uInline.fParagraphItem != slim_pix_nil) {
			para_pix = TPageEditor_ParentItem(editor, item->uInline.fParagraphItem);
			para = TPageEditor_LocateItem(editor, para_pix);
			if (para->fParaFlag & SLIM_EDITOR_PARA_FORMATTED) {
				/* Ugh!: 1 */
				open_inline = TPageEditor_LocateItem(editor, item->uInline.fParagraphItem);
				y = open_inline->fRect.fY;
				TPageEditor_UnlocateItem(editor, item->uInline.fParagraphItem);
				TPageEditor_InlineRelativeOffsetToParagraph(editor, box_pix, &rdx, &rdy);
				y += rdy;
				dummy = 0;
				fixed = TPageEditor_TransCoordToDoc(editor, item->uInline.fParagraphItem, &dummy, &y) & SLIM_EDITOR_TRANSCOORD_INFIXED;
				/* Ugh!: 2 */
				TPageEditor_CollectElementRect(editor, element_pix, &r, slim_nil, slim_nil, slim_nil, slim_true);
				if (r.fY != 0) {
					y = (r.fY < y) ? r.fY : y;
				}
			}
			TPageEditor_UnlocateItem(editor, para_pix);
		}
		block_pix = slim_pix_nil;
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		/* block_pix = box_pix; */
		break;
	case SLIM_EDITOR_TYPEID_TBODY:
		block_pix = TPageEditor_FirstChild(editor, block_pix);	/* TROW */
		if (block_pix == slim_pix_nil)
			break;
		/* fall through */
	case SLIM_EDITOR_TYPEID_TROW:
		block_pix = TPageEditor_FirstChild(editor, block_pix);	/* TCELL */
		if (block_pix == slim_pix_nil)
			break;
		block_pix = TPageEditor_FirstChild(editor, block_pix);	/* floatbase */
		if (block_pix == slim_pix_nil)
			break;
		block_pix = TPageEditor_FirstChild(editor, block_pix);
		break;
	case SLIM_EDITOR_TYPEID_TCOL:
		block_pix = TPageEditor_ParentItem(editor, block_pix);	/* TCOLGROUP */
		/* fall through */
	case SLIM_EDITOR_TYPEID_TCOLGROUP:
		block_pix = TPageEditor_ParentItem(editor, block_pix);	/* TABLE */
		block_pix = TPageEditor_ParentItem(editor, block_pix);
		break;
	case SLIM_EDITOR_TYPEID_LINEBREAK:
		para_pix = TPageEditor_ParentItem(editor, box_pix);
		para = TPageEditor_LocateItem(editor, para_pix);
		if (para->fParaFlag & SLIM_EDITOR_PARA_FORMATTED) {
			y = para->fRect.fY;
			dummy = 0;
			fixed = TPageEditor_TransCoordToDoc(editor, TPageEditor_ParentItem(editor, para_pix), &dummy, &y) & SLIM_EDITOR_TRANSCOORD_INFIXED;
			line_pix = TPageEditor_FirstChild(editor, para->fLineList);
			while (line_pix != slim_pix_nil) {
				line = TPageEditor_LocateItem(editor, line_pix);
				if (line->fEndItem == box_pix) {
					y += line->fRect.fY;
					TPageEditor_UnlocateItem(editor, line_pix);
					break;
				}
				TPageEditor_UnlocateItem(editor, line_pix);
				line_pix = TPageEditor_NextItem(editor, line_pix);
			}
		}
		TPageEditor_UnlocateItem(editor, para_pix);
		block_pix = slim_pix_nil;
		break;
	default:
		block_pix = slim_pix_nil;
		break;
	}
	TPageEditor_UnlocateItem(editor, box_pix);
	if (block_pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(editor, block_pix);
		if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FORMATTED) {
			y = 0;
			dummy = 0;
			fixed = TPageEditor_TransCoordToDoc(editor, block_pix, &dummy, &y) & SLIM_EDITOR_TRANSCOORD_INFIXED;
		}
		TPageEditor_UnlocateItem(editor, block_pix);
	}
	if (y == SLIM_INT_MIN)
		return slim_false;
	if (out_done != slim_nil)
		*out_done = slim_true;
	if (!fixed && self->fDisplayTop != y) {
		scrolled = slim_true;
		TPageLayout_ScrollToX(self, self->fDisplayLeft, y, in_draw);
	} else {
		scrolled = slim_false;
	}

	if (out_target != slim_nil) {
		ok = slim_false;
		for (;;) {
			element = TPageEditor_LocateItem(editor, element_pix);
			if (element->fType->fID != SLIM_EDITOR_TYPEID_ELEMENT) {
				SLIM_ASSERT(slim_false);
				ok = slim_true;
			} else if (element->fBindType != SLIM_EDITOR_BIND_OPTION && element->fBindType != SLIM_EDITOR_BIND_OPTGROUP) {
				*out_target = element->fEventTarget;
				ok = slim_true;
			}
			TPageEditor_UnlocateItem(editor, element_pix);
			if (ok)
				break;
			element_pix = TPageEditor_ParentItem(editor, element_pix);
		}
	}
	return scrolled;
}

void
TPageLayout_SetCanvasStyle(TPageLayout *self, TColor in_bg_color, TEditorStyle_BlockDisplayEx *in_style)
{
	if (in_bg_color == SLIM_COLOR_TRANSPARENT) {
		if (TPageLayout_IsTransparentCanvas(self)) {
			self->fCanvasBackgroundColor = SLIM_COLOR_TRANSPARENT;
		} else {
			self->fCanvasBackgroundColor = SLIM_COLOR_WHITE;	/* Ugh!: config */
		}
	} else {
		self->fCanvasBackgroundColor = in_bg_color;
	}
	slim_memcpy(&self->fCanvasStyle, in_style, sizeof(self->fCanvasStyle));
}

static slim_bool
TPageLayout_DoFragmentJumpX(TPageLayout *self, slim_bool in_draw)
{
	TContent cont;
	slim_pix target_pix;
	slim_bool scrolled, done, viewable;
	TPageDepot *depot = TBrowserPane_PageDepot(self->fPane);
	TPageFocusTarget *ft;
	TRect r;

	cont = self->fPane->fContent;
	if(MIMEInfo_IDIsWML(TContent_MIMEInfoClass(cont), TContent_ContentType(cont))){
		/* IDREF of WML causes intra deck transition */
		TPageEditor *editor = &self->fPageEditor;
		if (!(editor->fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE))
			return slim_false;
		self->fFlag &= ~SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
		return slim_false;
	}

	self->fFlag |= SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
	target_pix = slim_pix_nil;
	scrolled = TPageLayout_ScrollToNamedItem(self, &done, &target_pix, in_draw);

	if(done){
		self->fFlag &= ~(SLIM_LAYOUT_WAIT_DELAYEDSCROLL|SLIM_LAYOUT_PENDINGFOCUS_DONE);
		viewable = slim_false;

		if (target_pix && !(self->fClass->fFlag & SLIM_LAYOUT_DONOTFOCUS_NAMEDTARGET)) {
			/* if fragment target is viewable, set focus to the target */
			ft = TPageDepot_LocateItem(depot, target_pix);
			SLIM_ASSERT(ft->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET);
			if((ft->uEventTarget.fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) == SLIM_PAGEEVENT_TARGET_TABSTOP){
				viewable = TPageDepot_IsFocusTargetViewable(depot, target_pix, ft, 0, 0, &r);
			}
			TPageDepot_UnlocateItem(depot, target_pix);
			if (viewable) {
				self->fFlag |= SLIM_LAYOUT_PENDINGFOCUS_DONE;
				if (self->fPane->fBrowserWindow->fFocusedPane == self->fPane) {
					TBrowserWindow_SetFocus(self->fPane->fBrowserWindow, self->fPane, target_pix);
				} else {
					if (self->fPane->fFocusedEventTarget && self->fPane->fFocusedEventTarget != target_pix)
						self->fPane->fLastFocusedEventTarget = self->fPane->fFocusedEventTarget;
					self->fPane->fFocusedEventTarget = target_pix;
				}
				return scrolled;
			}
		}

		/* if current focus target is not viewable, clear current and previous focus targets */
		if (TPageDepot_AutoClearFocus(depot)) {
			self->fPane->fLastFocusedEventTarget = slim_pix_nil;
		} else {
			self->fFlag |= SLIM_LAYOUT_PENDINGFOCUS_DONE;
		}
	}
	return scrolled;
}

void
TPageLayout_DoFragmentJump(TPageLayout *self, slim_bool in_history, slim_bool in_draw)
{
	if (in_history) {
		TPageLayout_CheckDelayedScroll(self, in_draw);
	} else {
		TPageLayout_DoFragmentJumpX(self, in_draw);
	}

	if (!(self->fFlag & (SLIM_LAYOUT_EDITORFORMAT_BUSY|SLIM_LAYOUT_PENDINGFOCUS_DONE))
		&& TPageLayout_CheckPendingFocus(self)) {
		self->fFlag |= SLIM_LAYOUT_PENDINGFOCUS_DONE;
	}
}

slim_bool
TPageLayout_CheckDelayedScroll(TPageLayout *self, slim_bool in_draw)
{
	TPageDepot *depot;
	TPageEventTarget *evt;
	TRect r;
	slim_pix pix;
	slim_int dx, dy;
	slim_bool do_scroll, scrolled = slim_false, track;

	/* delayed scroll */
	if (self->fFlag & SLIM_LAYOUT_WAIT_DELAYEDSCROLL) {
		if (self->fPendingDisplayTop != -1) {
			if (self->fDocumentHeight - TPageLayout_ContentHeight(self) >= self->fPendingDisplayTop){
				do_scroll = slim_true;
			} else if (self->fPageEditor.fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE) {
				do_scroll = slim_true;
			} else {
				do_scroll = slim_false;
			}
			if (do_scroll) {
				scrolled = TPageLayout_ScrollToX(self, self->fPendingDisplayLeft, self->fPendingDisplayTop, in_draw);
				self->fFlag &= ~SLIM_LAYOUT_WAIT_DELAYEDSCROLL;
				TPageDepot_AutoClearFocus(&self->fPane->fPageDepot);
			}
		} else {
			SLIM_ASSERT(self->fPane->fContent && TContent_Fragment(self->fPane->fContent));
			scrolled = TPageLayout_DoFragmentJumpX(self, in_draw);
		}

		if (!(self->fFlag & SLIM_LAYOUT_WAIT_DELAYEDSCROLL)) {
			TPageLayout_PendingScrollAndFocus(self, -1, -1, self->fPendingFocusIndex);
			TPageLayout_TrackingTarget(self, -1, -1, -1);
		}
	}

	/* tracking scroll */
	if (self->fTrackingFocusTarget != slim_pix_nil && self->fTrackingFocusOffset == -1) {
		pix = self->fTrackingFocusTarget;
		depot = &self->fPane->fPageDepot;
		evt = TPageDepot_LocateItem(depot, pix);
		track = TPageDepot_EventTargetBoundRect(depot, evt, &r);
		TPageDepot_UnlocateItem(depot, pix);
		if (track) {
			if (TPageLayout_CalcTrackingScrollAmount(self, &r, &dx, &dy)) {
				scrolled = TPageLayout_ScrollByX(self, dx, dy, in_draw);
				TPageDepot_TrackFocusTarget(depot);
			} else if (pix == self->fPane->fFocusedEventTarget) {
				/* Ugh!: ad-hoc fix for incorrect bound rect in formatting table */
				self->fFlag |= SLIM_LAYOUT_CONTINUE_TRACKING;
				TPageDepot_AutoClearFocus(depot);
				self->fFlag &= ~SLIM_LAYOUT_CONTINUE_TRACKING;
			}
		}
	}

	return scrolled;
}

slim_bool
TPageLayout_CheckPendingFocus(TPageLayout *self)
{
	TPageEditor *editor;
	TPageDepot *depot;

	if (self->fPane->fContent == slim_nil ||
		(self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE))
		return slim_true;	/* ignore SetPendingFocus */

	editor = &self->fPageEditor;
	if (editor->fContextRoot == slim_pix_nil ||
		TPageEditor_ItemTypeID(editor, editor->fContextRoot) != SLIM_EDITOR_TYPEID_CONTEXT)
		return slim_true;	/* ignore SetPendingFocus */
	SLIM_ASSERT(editor->fEditorFlag & SLIM_EDITOR_FORMATAPPENDEDDONE);

	if (self->fFlag & SLIM_LAYOUT_WAIT_DELAYEDSCROLL)
		return slim_false;	/* wait for delayed scroll */
	if (self->fTrackingFocusOffset >= 0)
		return slim_false;	/* wait for resolving offset */

	depot = &self->fPane->fPageDepot;
	if (!TPageDepot_CheckAllInclusionsFixed(depot))
		return slim_false;	/* wait for fixing image size and replying to StartPlugin command */

	/* Ugh!: check mutation requests */

	TPageDepot_SyncEventTargetRect(&self->fPane->fPageDepot);
	if (depot->fFlag & SLIM_DEPOT_WAIT_EVENTTARGET_FORMATTED)
		return slim_false;	/* wait for formatting and sorting event targets */

	TPageDepot_SetPendingFocus(&self->fPane->fPageDepot);
	return slim_true;
}

