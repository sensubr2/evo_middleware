/*
	layout.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_LAYOUT_H_PRIVATE
#define SLIM_WWW_LAYOUT_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/* configuration */
#define SLIM_LAYOUT_CONFIG_MAX_PENDING_RECTS	2
#define SLIM_LAYOUT_CONFIG_UPDATE_INTERVAL		200
#define SLIM_LAYOUT_CONFIG_ROOTPANE_SCROLL		slim_true


/*             */
/* page layout */
/*             */

/* page layout defines view of document object */
/* page layout also handles user interaction mediating between native window system and document object */

/* class flag */
#define SLIM_LAYOUT_DONOTFOCUS_NAMEDTARGET		0x00000001
#define SLIM_LAYOUT_TRANSPARENT_CANVAS			0x00000010  /* For Root Pane only. In other pane, applied white color */

/* instance flag */
#define SLIM_LAYOUT_STARTED					0x00000001
#define SLIM_LAYOUT_SCROLLING_X_AUTO		0x00000000
#define SLIM_LAYOUT_SCROLLING_X_YES			0x00000002
#define SLIM_LAYOUT_SCROLLING_X_NO			0x00000004
#define SLIM_LAYOUT_SCROLLING_X_NEVER		0x00000006
#define SLIM_LAYOUT_SCROLLING_X_MASK		0x00000006
#define SLIM_LAYOUT_SCROLLING_Y_AUTO		0x00000000
#define SLIM_LAYOUT_SCROLLING_Y_YES			0x00000008
#define SLIM_LAYOUT_SCROLLING_Y_NO			0x00000010
#define SLIM_LAYOUT_SCROLLING_Y_NEVER		0x00000018
#define SLIM_LAYOUT_SCROLLING_Y_MASK		0x00000018
#define SLIM_LAYOUT_SCROLLING_X_ONCE_ASIS	0x00000000
#define SLIM_LAYOUT_SCROLLING_X_ONCE_AUTO	0x00000020
#define SLIM_LAYOUT_SCROLLING_X_ONCE_YES	0x00000040
#define SLIM_LAYOUT_SCROLLING_X_ONCE_NO		0x00000060
#define SLIM_LAYOUT_SCROLLING_X_ONCE_MASK	0x00000060
#define SLIM_LAYOUT_SCROLLING_Y_ONCE_ASIS	0x00000000
#define SLIM_LAYOUT_SCROLLING_Y_ONCE_AUTO	0x00000080
#define SLIM_LAYOUT_SCROLLING_Y_ONCE_YES	0x00000100
#define SLIM_LAYOUT_SCROLLING_Y_ONCE_NO		0x00000180
#define SLIM_LAYOUT_SCROLLING_Y_ONCE_MASK	0x00000180
#define SLIM_LAYOUT_HAS_V_SCROLL			0x00000200
#define SLIM_LAYOUT_HAS_H_SCROLL			0x00000400
#define SLIM_LAYOUT_FIXEDPOS_REMOVED		0x00000800
#define SLIM_LAYOUT_NEED_NOTIFY_DOCSIZE		0x00001000

#define SLIM_LAYOUT_WAIT_DELAYEDSCROLL		0x00002000
#define SLIM_LAYOUT_EDITORFORMAT_BUSY		0x00004000
#define SLIM_LAYOUT_PENDINGFOCUS_DONE		0x00008000
#define SLIM_LAYOUT_CONTINUE_TRACKING		0x00010000

#define SLIM_LAYOUT_SCROLLING_AUTO	(SLIM_LAYOUT_SCROLLING_X_AUTO|SLIM_LAYOUT_SCROLLING_Y_AUTO)
#define SLIM_LAYOUT_SCROLLING_YES	(SLIM_LAYOUT_SCROLLING_X_YES|SLIM_LAYOUT_SCROLLING_Y_YES)
#define SLIM_LAYOUT_SCROLLING_NO	(SLIM_LAYOUT_SCROLLING_X_NO|SLIM_LAYOUT_SCROLLING_Y_NO)
#define SLIM_LAYOUT_SCROLLING_NEVER (SLIM_LAYOUT_SCROLLING_X_NEVER|SLIM_LAYOUT_SCROLLING_Y_NEVER)
#define SLIM_LAYOUT_SCROLLING_MASK	(SLIM_LAYOUT_SCROLLING_X_MASK|SLIM_LAYOUT_SCROLLING_Y_MASK)

#define TPageLayout_ViewPortWidth(self) ((self)->fViewPortWidth)
#define TPageLayout_ViewPortHeight(self) ((self)->fViewPortHeight)
#define TPageLayout_RootBlockWidth(self) ((self)->fRootBlockWidth)
#define TPageLayout_RootBlockHeight(self) ((self)->fRootBlockHeight)
#define TPageLayout_VScrollBarWidth(self) ((self)->fVScrollBarWidth)
#define TPageLayout_HScrollBarHeight(self) ((self)->fHScrollBarHeight)
#define TPageLayout_StartBody(self) (TPageLayout_StartBodyX((self), SLIM_STYLE_ENUM_VISIBLE, SLIM_STYLE_ENUM_VISIBLE))
#define TPageLayout_SetScrollingX(self,scrolling) ((self)->fFlag = ((self)->fFlag & ~SLIM_LAYOUT_SCROLLING_X_MASK) | (scrolling))
#define TPageLayout_SetScrollingY(self,scrolling) ((self)->fFlag = ((self)->fFlag & ~SLIM_LAYOUT_SCROLLING_Y_MASK) | (scrolling))
#define TPageLayout_SetScrollingXOnce(self,scrolling) ((self)->fFlag = ((self)->fFlag & ~SLIM_LAYOUT_SCROLLING_X_ONCE_MASK) | (scrolling))
#define TPageLayout_SetScrollingYOnce(self,scrolling) ((self)->fFlag = ((self)->fFlag & ~SLIM_LAYOUT_SCROLLING_Y_ONCE_MASK) | (scrolling))
#define TPageLayout_ScrollBy(self, dx, dy) (TPageLayout_ScrollByX((self),(dx),(dy),slim_true))
#define TPageLayout_ScrollTo(self, x, y) (TPageLayout_ScrollToX((self),(x),(y),slim_true))
#define TPageLayout_BrowserPref(self)		(&(self)->fPane->fClass->fBrowser->fPref)
#define TPageLayout_IsEditorFormatBusy(self) ((self)->fFlag & SLIM_LAYOUT_EDITORFORMAT_BUSY ? slim_true : slim_false)
#define TPageLayout_ColumnRenderingAvailWidth(self) ((self)->fColumnRenderingAvailWidth)
#define TPageLayout_GetPaneGeometry(self, out_vp_w, out_vp_h, out_rb_w, out_rb_h, out_vscrollbar_w, out_hscrollbar_h) TPageLayout_GetPaneGeometryX(self, out_vp_w, out_vp_h, out_rb_w, out_rb_h, out_vscrollbar_w, out_hscrollbar_h, slim_true)
#define TPageLayout_IsTransparentCanvas(self)	((self)->fClass->fFlag & SLIM_LAYOUT_TRANSPARENT_CANVAS && (self)->fPane == TBrowserWindow_RootPane((self)->fPane->fBrowserWindow))

SLIM_END_C_LINKAGE

#endif
