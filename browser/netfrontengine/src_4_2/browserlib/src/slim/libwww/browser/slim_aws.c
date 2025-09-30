/*
	slim_aws.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#define TBrowserPane_AWSIF(self) ((self)->fBrowserWindow->fAWSInterface)
#define TBrowserPane_DrawRect(self) (&(self)->fPageLayout.fDrawRect)
#define TBrowserPane_ClipRect(self) (&(self)->fPageLayout.fClipRect)

#ifdef MEMORY_CRISIS_STB_PATCH_Bug939
slim_int g_ActiveMemoryCrisisCount = 0;
slim_int g_MemoryCrisisCount = 0;
#endif

TFontDatabase *
TBrowserPane_AWSFontDatabase(TBrowserPane *self)
{
	return TBrowserPane_AWSIF(self)->fFontDatabase;
}

slim_bool
TBrowserPane_AWSGetButtonLabel(TBrowserPane *self, slim_int in_type, slim_int in_charset, slim_char **out_s, slim_int *out_len)
{
	slim_bool ret;
	if (TBrowserPane_AWSIF(self)->fGetButtonLabelProc) {
		SLIM_LOG_FUNCENTER(AWS, GetButtonLabel, 0, ("type=%d", in_type));
		ret = (*TBrowserPane_AWSIF(self)->fGetButtonLabelProc)(in_type, in_charset, out_s, out_len);
		SLIM_LOG_FUNCEXIT(("ret=%d", ret));
		return ret;
	}
	else
		return slim_false;
}

TAWSFont
TBrowserPane_AWSFindFont(TBrowserPane *self, TFontDatabaseFont *in_db_font, slim_int in_actual_size,
	slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	TAWSFont font;
	SLIM_LOG_FUNCENTER(AWS, FindFont, 0, ("actualSize=%d family=%s", in_actual_size, in_font_family));
	font = (*TBrowserPane_AWSIF(self)->fFindFontProc)(self->fAWSPane, in_db_font, in_actual_size, in_font_family,	in_font_style, in_charset);
	SLIM_LOG_FUNCEXIT(("ret=%d", font));
	return font;
}

void
TBrowserPane_AWSForgetFont(TBrowserPane *self, TAWSFont in_font)
{
	SLIM_LOG_FUNCENTER(AWS, ForgetFont, in_font, (""));
	(*TBrowserPane_AWSIF(self)->fForgetFontProc)(in_font);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSGetFontMetricsInfo(TBrowserPane *self, TAWSFont in_font, TFontMetricsInfo *out_info)
{
	SLIM_LOG_FUNCENTER(AWS, GetFontMetricsInfo, 0, ("font=%d", in_font));
	(*TBrowserPane_AWSIF(self)->fGetFontMetricsInfoProc)(self->fAWSPane, in_font, out_info);
	SLIM_LOG_FUNCEXIT(("Ascent=%d Descent=%d Height=%d XHeight=%d LineHeight=%d",
		out_info->fAscent, out_info->fDescent, out_info->fHeight, out_info->fXHeight, out_info->fLineHeight));
}

slim_bool
TBrowserPane_AWSGetFontCharWidthInfo(TBrowserPane *self, TAWSFont in_font, slim_int in_charset,
	TFontCharWidthInfo *out_info)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, GetFontCharWidthInfo, 0, ("font=%d", in_font));
	ans = (*TBrowserPane_AWSIF(self)->fGetFontCharWidthInfoProc)(self->fAWSPane, in_font, in_charset, out_info);
	SLIM_LOG_FUNCEXIT(("ret=%d", ans));
	return ans;
}

slim_int
TBrowserPane_AWSGetCharsWidth(TBrowserPane *self, TAWSFont in_font, slim_char *in_s, slim_int in_len,
		slim_int in_charset)
{
	slim_int result;
	SLIM_LOG_FUNCENTER(AWS, GetCharsWidth, 0, ("font=%d s=0x%08x len=%d", in_font, in_s, in_len));
	result = (*TBrowserPane_AWSIF(self)->fGetCharsWidthProc)(self->fAWSPane, in_font, in_s, in_len, in_charset);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

void
TBrowserPane_AWSGetSymbolMarkerMetrics(TBrowserPane *self, TAWSFont in_font, slim_int in_symbol,
	slim_int *out_width, slim_int *out_ascent, slim_int *out_descent)
{
	SLIM_LOG_FUNCENTER(AWS, GetSymbolMarkerMetrics, 0, ("font=%d symbol=%d", in_font, in_symbol));
	(*TBrowserPane_AWSIF(self)->fGetSymbolMarkerMetricsProc)
				  (self->fAWSPane, in_font, in_symbol, out_width, out_ascent, out_descent);
	SLIM_LOG_FUNCEXIT(("width=%d ascent=%d descent=%d", *out_width, *out_ascent, *out_descent));
}

TAWSDrawContext
TBrowserPane_AWSGetDrawContext(TBrowserPane *self, TRect *in_r)
{
	TAWSDrawContext dc;

	SLIM_LOG_FUNCENTER(AWS, GetDrawContext, 0, ("(%d,%d):(%d,%d)", in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight));
	dc = (*TBrowserPane_AWSIF(self)->fGetDrawContextProc)(self->fAWSPane, in_r);
	SLIM_LOG_FUNCEXIT(("ret=%d", dc));
	TPageLayout_ContentRect(&self->fPageLayout, TBrowserPane_DrawRect(self));
	TRect_SetRect(TBrowserPane_ClipRect(self), TBrowserPane_DrawRect(self));
	return dc;
}

void
TBrowserPane_AWSReleaseDrawContext(TBrowserPane *self, TAWSDrawContext in_dc)
{
	SLIM_LOG_FUNCENTER(AWS, ReleaseDrawContext, in_dc, (""));
	(*TBrowserPane_AWSIF(self)->fReleaseDrawContextProc)(self->fAWSPane, in_dc);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSDrawText(TBrowserPane *self, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
	TRect r;

#ifndef SLIM_ENABLE_DRAWSPACE
	if (in_info->fColor == SLIM_COLOR_TRANSPARENT)
		return;
	if (in_len == 0)
		return;
	if (in_len == 1) {
		if (slim_iswhite((slim_int)*in_s))
			return;
	}
#endif
	TRect_SetXYWH(&r, in_info->fX, in_info->fY, in_info->fWidth, in_info->fHeight);
	if (TRect_IntersectRect(&r, TBrowserPane_ClipRect(self), slim_nil)) {
		SLIM_LOG_FUNCENTER(AWS, DrawText, in_dc, ("(%d,%d):(%d,%d) len=%d %d", in_info->fX, in_info->fY, in_info->fWidth, in_info->fHeight, in_len, *in_s));
		(*TBrowserPane_AWSIF(self)->fDrawTextProc)(self->fAWSPane, in_dc, in_s, in_len, in_info);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSFillRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
	TRect r;

	if (TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, FillRect, in_dc, ("(%d,%d):(%d,%d)", r.fX, r.fY, r.fWidth, r.fHeight));
		(*TBrowserPane_AWSIF(self)->fFillRectProc)(self->fAWSPane, in_dc, &r, in_color);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
		slim_int in_src_x, slim_int in_src_y)
{
	TRect r;

	if (TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, BitBlt, in_dc, ("(%d,%d):(%d,%d) src=(%d,%d)", r.fX, r.fY, r.fWidth, r.fHeight, in_src_x, in_src_y));
		(*TBrowserPane_AWSIF(self)->fBitBltProc)(self->fAWSPane, in_dc, in_pixmap, &r,
															   in_src_x + r.fX - in_r->fX, in_src_y + r.fY - in_r->fY);
		SLIM_LOG_FUNCEXIT((""));
	}
}

#ifdef USE_EXT_RESIZE
void
TBrowserPane_AWSStretchBitBlt(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,TRect *in_src_rect ,TRect *in_clip,
                       slim_int in_src_x, slim_int in_src_y)
{
    TRect r;
    /* SLIM_DP(("TBrowserPane_AWSStretchBitBlt rect : Height:%d    Widtht :%d ",in_clip->fHeight,in_clip->fWidth)); */

    if (TRect_IntersectRect(in_clip, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
        (*TBrowserPane_AWSIF(self)->fStretchBitBltProc)(self->fAWSPane, in_dc, in_pixmap,in_src_rect, &r,
            in_src_x + r.fX - in_clip->fX, in_src_y + r.fY - in_clip->fY);

    }
}
#endif /*USE_EXT_RESIZE*/

void
TBrowserPane_AWSTilePixelMap(TBrowserPane *self, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
		slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r;

	if (TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, TilePixelMap, in_dc, ("repeatX=%d repeatY=%d", in_repeat_x, in_repeat_y));
		(*TBrowserPane_AWSIF(self)->fTilePixelMapProc)(self->fAWSPane, in_dc, in_pixmap, &r,
													   in_pos_x - r.fX + in_r->fX, in_pos_y - r.fY + in_r->fY, in_repeat_x, in_repeat_y);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSDrawBorder(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r,
		TColor *in_color, slim_int *in_style)
{
	TRect r;

	if (TRect_IntersectRect(in_outer_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, DrawBorder, in_dc,
						   ("outer=(%d,%d):(%d,%d) inner=(%d,%d):(%d,%d)",
							in_outer_r->fX, in_outer_r->fY,
							in_outer_r->fWidth, in_outer_r->fHeight,
							in_inner_r->fX, in_inner_r->fY,
							in_inner_r->fWidth, in_inner_r->fHeight));
		(*TBrowserPane_AWSIF(self)->fDrawBorderProc)
			(self->fAWSPane, in_dc, in_outer_r, in_inner_r, in_color, in_style);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSDrawFocusOutline(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size)
{
	TRect r;

	r = *in_r;
	TRect_Inset(&r, -in_size, -in_size);
	if (TRect_IntersectRect(&r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r) && in_size > 0) {
		SLIM_LOG_FUNCENTER(AWS, DrawFocusOutline, in_dc,
						   ("(%d,%d):(%d,%d) size=%d",
							in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight, in_size));
		(*TBrowserPane_AWSIF(self)->fDrawFocusOutlineProc)(self->fAWSPane, in_dc, in_r, in_size);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSDrawSymbolMarker(TBrowserPane *self, TAWSDrawContext in_dc, TAWSFont in_font,
		slim_int in_symbol, TRect *in_r, TColor in_color)
{
	TRect r;

	if (in_color == SLIM_COLOR_TRANSPARENT)
		return;
	if (TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, DrawSymbolMarker, in_dc, ("symbol=%d", in_symbol));
		(*TBrowserPane_AWSIF(self)->fDrawSymbolMarkerProc)(self->fAWSPane, in_dc, in_font, in_symbol, in_r, in_color);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSScrollPane(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	SLIM_LOG_FUNCENTER(AWS, ScrollPane, in_dc, ("dx=%d dy=%d", in_dx, in_dy));
	(*TBrowserPane_AWSIF(self)->fScrollPaneProc)(self->fAWSPane, in_dc, in_r, in_dx, in_dy);
	SLIM_LOG_FUNCEXIT((""));
#ifdef MEMORY_CRISIS_STB_PATCH_Bug939
	g_ActiveMemoryCrisisCount = 0;
#endif
}

void
TBrowserPane_AWSCopyArea(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
	TRect r;

	if (TBrowserPane_AWSIF(self)->fCopyAreaProc == slim_nil)
		return;

	SLIM_ASSERT(in_r);

	if (SLIM_ABS(in_dx) < in_r->fWidth && SLIM_ABS(in_dy) < in_r->fHeight
		&& TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, CopyArea, in_dc, ("dx=%d dy=%d", in_dx, in_dy));
		(*TBrowserPane_AWSIF(self)->fCopyAreaProc)(self->fAWSPane, in_dc, in_r, in_dx, in_dy);
		SLIM_LOG_FUNCEXIT((""));
	}
}

void
TBrowserPane_AWSInvalRect(TBrowserPane *self, TRect *in_r)
{
	TRect r;

	if (TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, InvalRect, 0, ("(%d,%d):(%d,%d)", r.fX, r.fY, r.fWidth, r.fHeight));
		(*TBrowserPane_AWSIF(self)->fInvalRectProc)(self->fAWSPane, &r);
		SLIM_LOG_FUNCEXIT((""));
		self->fPaneFlag |= SLIM_PANE_HAS_INVALIDATED_RECT;
	}
}

void
TBrowserPane_AWSUpdatePane(TBrowserPane *self)
{
	if (!TBrowserPane_HasInvalidatedRect(self) || self->fUpdateLockCount > 0)
		return;
	(*TBrowserPane_AWSIF(self)->fUpdatePaneProc)(self->fAWSPane);
	SLIM_LOG_MSG(("AWS:UpdatePane pane=%d", self));
	self->fPaneFlag &= ~SLIM_PANE_HAS_INVALIDATED_RECT;
}

void
TBrowserPane_AWSGetClipRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *out_r)
{
	(*TBrowserPane_AWSIF(self)->fGetClipRectProc)(self->fAWSPane, in_dc, out_r);
	SLIM_LOG_MSG(("AWS GetClipRect pane=0x%08x", self));
	TRect_IntersectRect(out_r, TBrowserPane_DrawRect(self), TBrowserPane_ClipRect(self));
}

void
TBrowserPane_AWSSetClipRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r)
{
	TRect_IntersectRect(in_r, TBrowserPane_DrawRect(self), TBrowserPane_ClipRect(self));
	(*TBrowserPane_AWSIF(self)->fSetClipRectProc)(self->fAWSPane, in_dc, in_r);
	SLIM_LOG_MSG(("AWS SetClipRect pane=0x%08x", self));
}

void
TBrowserPane_AWSSetPaneTitle(TBrowserPane *self, TString in_title, slim_int in_charset)
{
#ifdef SLIM_CONFIG_USE_BIDI
	slim_byte *buf;
	slim_int len;
	TString title = slim_nil;

	if (in_title != slim_nil) {
		buf = TString_Lock(in_title);
		len = slim_strlen(buf);
		/*
		 * IE6, Firefox and Opera8 reorder title string as "direction: ltr; unicode-bidi: normal;".
		 */
		slim_bidi_make_display_text(buf, len, in_charset, SLIM_BIDI_FLAG_LTR, &title);
		TString_Unlock(in_title);
	}

	(*TBrowserPane_AWSIF(self)->fSetPaneTitleProc)(
		self->fAWSPane, title != slim_nil ? title : in_title, in_charset);

	if (title != slim_nil) {
		TString_Delete(title);
	}
#else
	(*TBrowserPane_AWSIF(self)->fSetPaneTitleProc)(self->fAWSPane, in_title, in_charset);
	SLIM_LOG_MSG(("AWS SetPaneTitle pane=0x%08x", self));
#endif
}

void
TBrowserPane_AWSShowPaneScroll(TBrowserPane *self, slim_int in_which, slim_bool in_show)
{
	(*TBrowserPane_AWSIF(self)->fShowPaneScrollProc)(self->fAWSPane, in_which, in_show);
	SLIM_LOG_MSG(("AWS ShowPaneScroll pane=0x%08x", self));
}

void
TBrowserPane_AWSSetPaneScrollPos(TBrowserPane *self, slim_int in_which, slim_int in_start, slim_int in_len,
		slim_int in_denom)
{
	(*TBrowserPane_AWSIF(self)->fSetPaneScrollPosProc)(self->fAWSPane, in_which, in_start, in_len, in_denom);
	SLIM_LOG_MSG(("AWS SetPaneScrollPos pane=0x%08x", self));
}

void
TBrowserPane_AWSGetPaneGeometry(TBrowserPane *self, slim_int *out_width, slim_int *out_height)
{
	SLIM_LOG_FUNCENTER(AWS, GetPaneGeometry, 0, (""));
	(*TBrowserPane_AWSIF(self)->fGetPaneGeometryProc)(self->fAWSPane, out_width, out_height);
	SLIM_LOG_FUNCEXIT(("width=%d height=%d", *out_width, *out_height));
}

void
TBrowserPane_AWSGetPaneVirtualGeometry(TBrowserPane *self, slim_int *out_width, slim_int *out_height)
{
	SLIM_LOG_FUNCENTER(AWS, GetPaneVirtualGeometry, 0, (""));
	(*TBrowserPane_AWSIF(self)->fGetPaneVirtualGeometryProc)(self->fAWSPane, out_width, out_height);
	SLIM_LOG_FUNCEXIT(("width=%d height=%d", *out_width, *out_height));
}

void
TBrowserPane_AWSGetPaneScrollBarSize(TBrowserPane *self, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height)
{
	SLIM_LOG_FUNCENTER(AWS, GetPaneScrollBarSize, 0, (""));
	(*TBrowserPane_AWSIF(self)->fGetPaneScrollBarSizeProc)(self->fAWSPane, out_vscrollbar_width, out_hscrollbar_height);
	SLIM_LOG_FUNCEXIT(("vscrollbar_width=%d hscrollbar_height=%d", *out_vscrollbar_width, *out_hscrollbar_height));
}

slim_bool
TBrowserPane_AWSGetPanePosition(TBrowserPane *self, TBrowserPane *in_base_pane,
								slim_int in_flag, slim_int *out_x, slim_int *out_y)
{
	TAWSPane base_pane;
	slim_bool ans;

	if (self == slim_nil || self->fAWSPane == slim_nil)
		return slim_false;
	if (in_base_pane) {
		base_pane = in_base_pane->fAWSPane;
		if (base_pane == slim_nil)
			return slim_false;
	} else {
		base_pane = slim_nil;
	}
	ans = (*TBrowserPane_AWSIF(self)->fGetPanePositionProc)
		(self->fAWSPane, base_pane, in_flag, out_x, out_y);
	SLIM_LOG_MSG(("AWS:GetPanePosition pane=%d", self));
	return ans;
}

void
TBrowserPane_AWSSetCursor(TBrowserPane *self, TAWSCursorInfo *in_info)
{
	SLIM_LOG_FUNCENTER(AWS, SetCursor, 0, ("style=%d ctx=%d", TAWSCursorInfo_StyleShape(in_info), TAWSCursorInfo_ContextShape(in_info)));
	(*TBrowserPane_AWSIF(self)->fSetCursorProc)
		(self->fBrowserWindow->fAWSWindow, self->fAWSPane, in_info);
	SLIM_LOG_FUNCEXIT((""));
}

slim_bool
TBrowserPane_AWSNewSplitPane(TBrowserPane *self, TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, NewSplitPane, 0, (""));
	ans = (*TBrowserPane_AWSIF(self)->fNewSplitPaneProc)
		(self->fBrowserWindow->fAWSWindow, self->fAWSSplitter, self->fAWSPane, out_splitter, out_pane);
	SLIM_LOG_FUNCEXIT(("ret=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSApplyFrameSetSchema(TBrowserPane *self, TFrameSetSchema *in_schema,
									TAWSSplitter *in_splitter, TAWSPane *in_pane)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, ApplyFrameSetSchema, 0, (""));
	ans = (*TBrowserPane_AWSIF(self)->fApplyFrameSetSchemaProc)
				  (self->fBrowserWindow->fAWSWindow, self->fAWSSplitter, self->fAWSPane,
				  in_schema, in_splitter, in_pane);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

void
TBrowserPane_AWSCancelFrameSetSchema(TBrowserPane *self)
{
	SLIM_LOG_FUNCENTER(AWS, CancelFrameSetSchema, 0, (""));
	(*TBrowserPane_AWSIF(self)->fCancelFrameSetSchemaProc)
				  (self->fBrowserWindow->fAWSWindow, self->fAWSSplitter, self->fAWSPane);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSDeleteSplitPane(TBrowserPane *self)
{
	if (self->fPaneFlag & SLIM_PANE_HAS_OWN_SPLITTER) {
		SLIM_LOG_FUNCENTER(AWS, DeleteSplitPane, 0, (""));
		(*TBrowserPane_AWSIF(self)->fDeleteSplitPaneProc)(self->fAWSSplitter, self->fAWSPane);
		SLIM_LOG_FUNCEXIT((""));
	} else {
		SLIM_LOG_FUNCENTER(AWS, DeleteSplitPane, 0, (""));
		(*TBrowserPane_AWSIF(self)->fDeleteSplitPaneProc)(slim_nil, self->fAWSPane);
		SLIM_LOG_FUNCEXIT((""));
	}
}

slim_bool
TBrowserPane_AWSSelectPane(TBrowserPane *self, slim_bool in_select)
{
	TBrowserPane *parent, *root;
	slim_bool ans;

	if (TBrowserPane_AWSIF(self)->fSelectPaneProc == slim_nil)
		return slim_false;
	parent = self->fParent;
	if (!parent)
		return slim_false;
	root = self->fBrowserWindow->fRootPane;
	SLIM_LOG_FUNCENTER(AWS, SelectPane, 0, ("select=%d", in_select));
	ans = (*TBrowserPane_AWSIF(self)->fSelectPaneProc)
		(self->fBrowserWindow->fAWSWindow, root->fAWSSplitter, root->fAWSPane,
		 parent->fAWSPane, self->fAWSSplitter, self->fAWSPane, in_select);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSNewInsidePane(TBrowserPane *self, TRect *in_r, TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, NewInsidePane, 0, ("width=%d height=%d", in_r->fWidth, in_r->fHeight));
	ans = (*TBrowserPane_AWSIF(self)->fNewInsidePaneProc)
		(self->fBrowserWindow->fAWSWindow, self->fAWSSplitter, self->fAWSPane, in_r, out_splitter, out_pane);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

void
TBrowserPane_AWSDeleteInsidePane(TBrowserPane *self)
{
	SLIM_LOG_FUNCENTER(AWS,DeleteInsidePane, 0, (""));
	(*TBrowserPane_AWSIF(self)->fDeleteInsidePaneProc)(self->fAWSSplitter, self->fAWSPane);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSShowInsidePane(TBrowserPane *self, TAWSDrawContext in_dc, slim_bool in_show)
{
	SLIM_LOG_FUNCENTER(AWS, ShowInsidePane, 0, ("show=%d", in_show));
	(*TBrowserPane_AWSIF(self)->fShowInsidePaneProc)(self->fAWSSplitter, self->fAWSPane, in_dc, in_show);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSMoveInsidePaneTo(TBrowserPane *self, slim_int in_x, slim_int in_y)
{
	SLIM_LOG_FUNCENTER(AWS, moveInsidePaneTo, 0, ("(%d,%d)", in_x, in_y));
	(*TBrowserPane_AWSIF(self)->fMoveInsidePaneToProc)(self->fAWSSplitter, self->fAWSPane, in_x, in_y);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSResizeInsidePane(TBrowserPane *self, slim_int in_width, slim_int in_height)
{
	SLIM_LOG_FUNCENTER(AWS, ResizeInsidePane, 0, ("width=%d height=%d", in_width, in_height));
	(*TBrowserPane_AWSIF(self)->fResizeInsidePaneProc)(self->fAWSSplitter, self->fAWSPane, in_width, in_height);
	SLIM_LOG_FUNCEXIT((""));
}

slim_bool
TBrowserPane_AWSChangeChildPaneType(TBrowserPane *self, TBrowserPane *in_child_pane, slim_bool in_inside_pane)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, ChangeChildPaneType, 0, (""));
	ans = (*TBrowserPane_AWSIF(self)->fChangeChildPaneTypeProc)(self->fAWSSplitter, self->fAWSPane,
		in_child_pane->fAWSSplitter, in_child_pane->fAWSPane, in_inside_pane);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

TAWSControl
TBrowserPane_AWSNewControl(TBrowserPane *self, TAWSControlInfo *in_info)
{
	TAWSControl result;
	SLIM_LOG_FUNCENTER(AWS, NewControl, 0, (""));
	result = (*TBrowserPane_AWSIF(self)->fNewControlProc)(in_info);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

slim_bool
TBrowserPane_AWSSetControlValue(TBrowserPane *self, TAWSControl in_control, TPageInputValue *in_value)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, SetControlValue, in_control, (""));
	ans = (*TBrowserPane_AWSIF(self)->fSetControlValueProc)(in_control, in_value);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSGetControlValue(TBrowserPane *self, TAWSControl in_control, TPageInputValue *out_value)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, GetControlValue, in_control, (""));
	ans = (*TBrowserPane_AWSIF(self)->fGetControlValueProc)(in_control, out_value);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSAddSelectItem(TBrowserPane *self, TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, AddSelectItem, in_control, (""));
	ans = (*TBrowserPane_AWSIF(self)->fAddSelectItemProc)(in_control, in_info, in_next_info);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSRemoveSelectItem(TBrowserPane *self, TAWSControl in_control, slim_pix in_page_input_pix, slim_int in_n)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, RemoveSelectItem, in_control, ("n=%d", in_n));
	ans = (*TBrowserPane_AWSIF(self)->fRemoveSelectItemProc)(in_control, in_page_input_pix, in_n);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSAddOptGroup(TBrowserPane *self, TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_optgroup)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, AddOptGroup, in_control, (""));
	ans = (*TBrowserPane_AWSIF(self)->fAddOptGroupProc)(in_control, in_info, in_next_info, out_optgroup);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

slim_bool
TBrowserPane_AWSRemoveOptGroup(TBrowserPane *self, TAWSControl in_control, slim_pix in_page_input_pix, slim_opaque in_optgroup)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, RemoveOptGroup, in_control, (""));
	ans = (*TBrowserPane_AWSIF(self)->fRemoveOptGroupProc)(in_control, in_page_input_pix, in_optgroup);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

void
TBrowserPane_AWSShowControl(TBrowserPane *self, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show)
{
	SLIM_LOG_FUNCENTER(AWS, ShowControl, in_control, ("type=%d show=%d", in_type, in_show));
	(*TBrowserPane_AWSIF(self)->fShowControlProc)(self->fAWSPane, in_dc, in_control, in_type, in_show);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSMoveControlTo(TBrowserPane *self, TAWSControl in_control, slim_int in_type, slim_int in_x,
		slim_int in_y)
{
	SLIM_LOG_FUNCENTER(AWS, MoveControlTo , in_control, ("type=%d (%d,%d)", in_type, in_x, in_y));
	(*TBrowserPane_AWSIF(self)->fMoveControlToProc)(self->fAWSPane, in_control, in_type, in_x, in_y);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSDeleteControl(TBrowserPane *self, TAWSControl in_control, slim_int in_type)
{
	SLIM_LOG_FUNCENTER(AWS, DeleteControl, in_control, ("type=%d", in_type));
	(*TBrowserPane_AWSIF(self)->fDeleteControlProc)(self->fAWSPane, in_control, in_type);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSEnterControlEdit(TBrowserPane *self, TAWSControl in_control)
{
	SLIM_LOG_FUNCENTER(AWS, EnterControlEdit, in_control, (""));
	(*TBrowserPane_AWSIF(self)->fEnterControlEditProc)(self->fAWSPane, in_control);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserPane_AWSNotifyFocus(TBrowserPane *self, TAWSWindow in_focused_window, TAWSPane in_focused_pane, TAWSControl in_focused_control, TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_blur_control)
{
	SLIM_LOG_FUNCENTER(AWS, NotifyFocus, 0, (""));
	(*TBrowserPane_AWSIF(self)->fNotifyFocusProc)(in_focused_window, in_focused_pane, in_focused_control,
																in_blur_window, in_blur_pane, in_blur_control);
	SLIM_LOG_FUNCEXIT((""));
}

slim_bool
TBrowserPane_AWSWMLDoButtonAdd(TBrowserPane *self, slim_char *in_s, slim_int in_l, slim_int in_charset,
		slim_int in_type, slim_bool in_option, slim_pix in_pix)
{
	slim_bool ans;
	SLIM_LOG_FUNCENTER(AWS, WMLDoButtonAdd, 0, ("type=%d option=%d", in_type, in_option));
	ans = (*TBrowserPane_AWSIF(self)->fWMLDoButtonAddProc)
				  (self->fAWSPane, in_s, in_l, in_charset, in_type, in_option, in_pix);
	SLIM_LOG_FUNCEXIT(("ans=%d", ans));
	return ans;
}

void
TBrowserPane_AWSWMLDoButtonRemoveAll(TBrowserPane *self)
{
	SLIM_LOG_FUNCENTER(AWS, WMLDoButtonRemoveAll, 0, (""));
	(*TBrowserPane_AWSIF(self)->fWMLDoButtonRemoveAllProc)(self->fAWSPane);
	SLIM_LOG_FUNCEXIT((""));
}

void
TBrowserWindow_AWSSetBrowserPane(TBrowserWindow *self, TAWSPane in_aws_pane, TBrowserPane *in_pane)
{
	SLIM_LOG_FUNCENTER(AWS, SetBrowserPane, 0, ("BrowserPane=%d AWSPane=%d", in_pane, in_aws_pane));
	(*self->fAWSInterface->fSetBrowserPaneProc)(in_aws_pane, in_pane);
	SLIM_LOG_FUNCEXIT((""));
}

#if 0
TAWSWindow
BrowserWindow_AWSNewWindow(TBrowserWindowClass *in_class, slim_char *in_features, TBrowserWindow **out_window)
{
	return (*in_class->fBrowserPaneClass->fAWSInterface->fNewWindowProc)(in_features, out_window);
}
#endif

void
TBrowserWindow_AWSDeleteWindow(TBrowserWindow *self)
{
	SLIM_LOG_FUNCENTER(AWS, DeleteWindow, 0, (""));
	(*self->fAWSInterface->fDeleteWindowProc)(self->fAWSWindow);
	SLIM_LOG_FUNCEXIT((""));
}

#ifdef SLIM_CONFIG_DEBUG
void
TBrowserPane_AWSFrameRect(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size, TColor in_color)
{
	TRect r;

	if (TRect_IntersectRect(in_r, TBrowserPane_ClipRect(self), &r) && !TRect_IsEmpty(&r)) {
		SLIM_LOG_FUNCENTER(AWS, FrameRect, in_dc, ("(%d,%d):(%d,%d) size=%d", in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight, in_size));
		(*TBrowserPane_AWSIF(self)->fFrameRectProc)(self->fAWSPane, in_dc, in_r, in_size, in_color);
		SLIM_LOG_FUNCEXIT((""));
	}
}
#endif

SLIM_API void
TAWSInterface_Init(TAWSInterface *self)
{
	slim_memset(self, 0, sizeof(TAWSInterface));
}

SLIM_API void
TAWSEmbedInterface_Init(TAWSEmbedInterface *self)
{
	slim_memset(self, 0, sizeof(TAWSEmbedInterface));
}

/*
 * AWSEventListener
 */

SLIM_API slim_bool
TAWSWindowEventListener_Initialize(TAWSEventListener *self, TBrowserWindow *in_win)
{
	if(!in_win)
		return slim_false;
	self->uBase.fType = SLIM_AWSEVL_TYPE_WINDOW;
	self->uBase.fBrowser = in_win->fApp;
	self->uWindow.fWindow = in_win;
	return slim_true;
}

SLIM_API slim_bool
TAWSPaneEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane)
{
	if(!in_pane)
		return slim_false;
	self->uBase.fType = SLIM_AWSEVL_TYPE_PANE;
	self->uBase.fBrowser = in_pane->fClass->fBrowser;
	self->uPane.fPane = in_pane;
	return slim_true;
}

SLIM_API slim_bool
TAWSPageInputEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	if(!in_pane || !in_pix)
		return slim_false;
	self->uBase.fType = SLIM_AWSEVL_TYPE_PAGEINPUT;
	self->uBase.fBrowser = in_pane->fClass->fBrowser;
	self->uPageInput.fPane = in_pane;
	self->uPageInput.fPix = in_pix;
	self->uPageInput.fEventSrcType = SLIM_AWSEVL_EV_SRC_TYPE_CONTROL;
	return slim_true;
}

SLIM_API void
TAWSPageInputEventListener_SetOptionIndex(TAWSEventListener *self, slim_int in_option_index)
{
	SLIM_ASSERT(self->uBase.fType == SLIM_AWSEVL_TYPE_PAGEINPUT);
	if (in_option_index < 0) {
		self->uPageInput.fEventSrcType = SLIM_AWSEVL_EV_SRC_TYPE_CONTROL;
	} else {
		self->uPageInput.fEventSrcType = SLIM_AWSEVL_EV_SRC_TYPE_OPTION;
		self->uPageInput.u.fOptionIndex = in_option_index;
	}
}

SLIM_API void
TAWSPageInputEventListener_SetOptGroup(TAWSEventListener *self, slim_opaque in_awsoptgroup)
{
	SLIM_ASSERT(self->uBase.fType == SLIM_AWSEVL_TYPE_PAGEINPUT);
	if (in_awsoptgroup == slim_nil) {
		self->uPageInput.fEventSrcType = SLIM_AWSEVL_EV_SRC_TYPE_CONTROL;
	} else {
		self->uPageInput.fEventSrcType = SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP;
		self->uPageInput.u.fAWSOptGroup = in_awsoptgroup;
	}
}

SLIM_API slim_bool
TAWSEmbedWindowEventListener_Initialize(TAWSEventListener *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	if(!in_pane || !in_pix)
		return slim_false;
	self->uBase.fType = SLIM_AWSEVL_TYPE_EMBED;
	self->uBase.fBrowser = in_pane->fClass->fBrowser;
	self->uEmbedWindow.fPane = in_pane;
	self->uEmbedWindow.fPix = in_pix;
	return slim_true;
}

SLIM_API void
TAWSEventListener_Finalize(TAWSEventListener *self)
{

}

/* event handling */
SLIM_API void
TAWSEventListener_OnKeyPressWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	SLIM_LOG_MSG(("TAWSEventListener_OnKeyPress code=%d char=%d mod=0x%08x", in_code, in_char, in_modifier));
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		SLIM_LOG_FUNCENTER(TBrowser, WindowNotifyKeyPress, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
		TBrowser_WindowNotifyKeyPressWithParam(self->uBase.fBrowser, self->uWindow.fWindow, in_code, in_char, in_modifier, in_param_holder_pix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyKeyPress, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
			TBrowser_PageInputNotifyKeyPressWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_code, in_char, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			SLIM_LOG_FUNCENTER(TBrowser, OptionNotifyKeyPress, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
			TBrowser_OptionNotifyKeyPressWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_code, in_char, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			SLIM_LOG_FUNCENTER(TBrowser, OptGroupNotifyKeyPress, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
			TBrowser_OptGroupNotifyKeyPressWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_code, in_char, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyKeyPress, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
		TBrowser_EmbedNotifyKeyPress(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_code, in_char, in_modifier);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_OnKeyReleaseWithParam(TAWSEventListener *self, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	SLIM_LOG_MSG(("TAWSEventListener_OnKeyRelease code=%d char=%d mod=0x%08x", in_code, in_char, in_modifier));
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		SLIM_LOG_FUNCENTER(TBrowser, WindowNotifyKeyRelease, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
		TBrowser_WindowNotifyKeyReleaseWithParam(self->uBase.fBrowser, self->uWindow.fWindow, in_code, in_char, in_modifier, in_param_holder_pix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyKeyRelease, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
			TBrowser_PageInputNotifyKeyReleaseWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_code, in_char, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			SLIM_LOG_FUNCENTER(TBrowser, OptionNotifyKeyRelease, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
			TBrowser_OptionNotifyKeyReleaseWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_code, in_char, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			SLIM_LOG_FUNCENTER(TBrowser, OptGroupNotifyKeyRelease, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
			TBrowser_OptGroupNotifyKeyReleaseWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_code, in_char, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyKeyRelease, 0, ("code=%d char=%d mod=%d", in_code, in_char, in_modifier));
		TBrowser_EmbedNotifyKeyRelease(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_code, in_char, in_modifier);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_OnMouseMoveWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	SLIM_LOG_MSG(("TAWSEventListener_OnMouseMove (%d,%d) mod=0x%08x", in_x, in_y, in_modifier));
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		SLIM_LOG_FUNCENTER(TBrowser, PaneNotifyMouseMove, 0, ("(%d,%d) mod=%d", in_x, in_y, in_modifier));
		TBrowser_PaneNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_modifier, in_param_holder_pix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyMouseMove, 0, ("(%d,%d) mod=%d", in_x, in_y, in_modifier));
			TBrowser_PageInputNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			SLIM_LOG_FUNCENTER(TBrowser, OptionNotifyMouseMove, 0, ("(%d,%d) mod=%d", in_x, in_y, in_modifier));
			TBrowser_OptionNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			SLIM_LOG_FUNCENTER(TBrowser, OptGroupNotifyMouseMove, 0, ("(%d,%d) mod=%d", in_x, in_y, in_modifier));
			TBrowser_OptGroupNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyMouseMove, 0, ("(%d,%d) mod=%d", in_x, in_y, in_modifier));
		TBrowser_EmbedNotifyMouseMove(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_modifier);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_OnMouseDragWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		SLIM_LOG_FUNCENTER(TBrowser, PaneNotifyMouseMove, 0, ("(%d,%d) mod=%d", in_x, in_y, in_modifier));
		TBrowser_PaneNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_modifier | SLIM_MOUSE_LEFT_MASK /* Ugh!: */, in_param_holder_pix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		in_modifier |= SLIM_MOUSE_LEFT_MASK;	/* Ugh!: */
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyMouseMove, 0, ("(%d,%d) mod=%d Control", in_x, in_y, in_modifier));
			TBrowser_PageInputNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			SLIM_LOG_FUNCENTER(TBrowser, OptionNotifyMouseMove, 0, ("(%d,%d) mod=%d Option", in_x, in_y, in_modifier));
			TBrowser_OptionNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			SLIM_LOG_FUNCENTER(TBrowser, OptGroupNotifyMouseMove, 0, ("(%d,%d) mod=%d OptGroup", in_x, in_y, in_modifier));
			TBrowser_OptGroupNotifyMouseMoveWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_modifier, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyMouseMove, 0, ("(%d,%d) mod=%d Embed", in_x, in_y, in_modifier));
		TBrowser_EmbedNotifyMouseMove(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_modifier | SLIM_MOUSE_LEFT_MASK /* Ugh!: */);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_OnMouseDownWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y,
							  slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	SLIM_LOG_MSG(("TAWSEventListener_OnMouseDown (%d,%d) button=%d mod=0x%08x detail=%d", in_x, in_y, in_button, in_modifier, in_detail));
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		SLIM_LOG_FUNCENTER(TBrowser, PaneNotifyMouseDown, 0, ("(%d,%d) button=%d mod=%d detail=%d", in_x, in_y, in_button, in_modifier, in_detail));
		TBrowser_PaneNotifyMouseDownWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyMouseDown, 0, ("(%d,%d) button=%d mod=%d detail=%d Control", in_x, in_y, in_button, in_modifier, in_detail));
			TBrowser_PageInputNotifyMouseDownWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			SLIM_LOG_FUNCENTER(TBrowser, OptionNotifyMouseDown, 0, ("(%d,%d) button=%d mod=%d detail=%d Option", in_x, in_y, in_button, in_modifier, in_detail));
			TBrowser_OptionNotifyMouseDownWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			SLIM_LOG_FUNCENTER(TBrowser, OptGroupNotifyMouseDown, 0, ("(%d,%d) button=%d mod=%d detail=%d OptGroup", in_x, in_y, in_button, in_modifier, in_detail));
			TBrowser_OptGroupNotifyMouseDownWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyMouseDown, 0, ("(%d,%d) button=%d mod=%d detail=%d Embed", in_x, in_y, in_button, in_modifier, in_detail));
		TBrowser_EmbedNotifyMouseDown(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_button, in_modifier, in_detail);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_OnMouseUpWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y,
							slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	SLIM_LOG_MSG(("TAWSEventListener_OnMouseUp (%d,%d) button=%d mod=0x%08x detail=%d", in_x, in_y, in_button, in_modifier, in_detail));
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		SLIM_LOG_FUNCENTER(TBrowser, PaneNotifyMouseUp, 0, ("(%d,%d) button=%d mod=%d detail=%d", in_x, in_y, in_button, in_modifier, in_detail));
		TBrowser_PaneNotifyMouseUpWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyMouseUp, 0, ("(%d,%d) button=%d mod=%d detail=%d Control", in_x, in_y, in_button, in_modifier, in_detail));
			TBrowser_PageInputNotifyMouseUpWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			SLIM_LOG_FUNCENTER(TBrowser, OptionNotifyMouseUp, 0, ("(%d,%d) button=%d mod=%d detail=%d Option", in_x, in_y, in_button, in_modifier, in_detail));
			TBrowser_OptionNotifyMouseUpWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			SLIM_LOG_FUNCENTER(TBrowser, OptGroupNotifyMouseUp, 0, ("(%d,%d) button=%d mod=%d detail=%d OptGroup", in_x, in_y, in_button, in_modifier, in_detail));
			TBrowser_OptGroupNotifyMouseUpWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			SLIM_LOG_FUNCEXIT((""));
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyMouseUp, 0, ("(%d,%d) button=%d mod=%d detail=%d Embed", in_x, in_y, in_button, in_modifier, in_detail));
		TBrowser_EmbedNotifyMouseUp(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_button, in_modifier, in_detail);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_OnMouseWheelWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_holder_pix)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		TBrowser_PaneNotifyMouseWheelWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			TBrowser_PageInputNotifyMouseWheelWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			TBrowser_OptionNotifyMouseWheelWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			TBrowser_OptGroupNotifyMouseWheelWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_modifier, in_wheel_delta, in_detail, in_param_holder_pix);
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		TBrowser_EmbedNotifyMouseWheel(self->uBase.fBrowser, self->uPane.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_modifier, in_wheel_delta, in_detail);
		break;
	}
}

SLIM_API void
TAWSEventListener_OnClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y,
						  slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		TBrowser_PaneNotifyClickWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			TBrowser_PageInputNotifyClickWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			TBrowser_OptionNotifyClickWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			TBrowser_OptGroupNotifyClickWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		TBrowser_EmbedNotifyClick(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_button, in_modifier, in_detail);
		break;
	}
}

SLIM_API void
TAWSEventListener_OnDblClickWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y,
							slim_int in_button, slim_int in_modifier, slim_pix in_param_holder_pix)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		TBrowser_PaneNotifyDblClickWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_button, in_modifier, in_param_holder_pix);
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			TBrowser_PageInputNotifyDblClickWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_button, in_modifier, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			TBrowser_OptionNotifyDblClickWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_button, in_modifier, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			TBrowser_OptGroupNotifyDblClickWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_button, in_modifier, in_param_holder_pix);
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		TBrowser_EmbedNotifyDblClick(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_button, in_modifier);
		break;
	}
}

SLIM_API void
TAWSEventListener_OnContextMenuWithParam(TAWSEventListener *self, slim_int in_x, slim_int in_y,
							slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_holder_pix)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		TBrowser_PaneNotifyContextMenuWithParam(self->uBase.fBrowser, self->uPane.fPane, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		switch (self->uPageInput.fEventSrcType) {
		case SLIM_AWSEVL_EV_SRC_TYPE_CONTROL:
			TBrowser_PageInputNotifyContextMenuWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTION:
			TBrowser_OptionNotifyContextMenuWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fOptionIndex, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			break;
		case SLIM_AWSEVL_EV_SRC_TYPE_OPTGROUP:
			TBrowser_OptGroupNotifyContextMenuWithParam(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, self->uPageInput.u.fAWSOptGroup, in_x, in_y, in_button, in_modifier, in_detail, in_param_holder_pix);
			break;
		}
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		TBrowser_EmbedNotifyContextMenu(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_x, in_y, in_button, in_modifier, in_detail);
		break;
	}
}

SLIM_API void
TAWSEventListener_OnPick(TAWSEventListener *self)
{
	if (self->uBase.fType == SLIM_AWSEVL_TYPE_PAGEINPUT) {
		SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyPick, 0, (""));
		TBrowser_PageInputNotifyPick(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix);
		SLIM_LOG_FUNCEXIT((""));
	}
}

#ifdef SLIM_CONFIG_USE_WML
SLIM_API void
TAWSEventListener_OnWMLAction(TAWSEventListener *self)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		SLIM_LOG_FUNCENTER(TBrowser, PageInputNotifyWMLAction, 0, (""));
		TBrowser_PageInputNotifyWMLAction(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix);
		SLIM_LOG_FUNCEXIT((""));
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		break;
	}
}
#endif /* SLIM_CONFIG_USE_WML */

SLIM_API void
TAWSEventListener_OnPaint(TAWSEventListener *self, TRect *in_rect, TAWSDrawContext in_dc)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		SLIM_LOG_FUNCENTER(TBrowser, EmbedNotifyPaint, 0, ("(%d,%d):(%d,%d)", in_rect->fX, in_rect->fY, in_rect->fWidth, in_rect->fHeight));
		TBrowser_EmbedNotifyPaint(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_rect, in_dc);
		SLIM_LOG_FUNCEXIT((""));
		break;
	}
}

SLIM_API void
TAWSEventListener_SetCursorContextShape(TAWSEventListener *self, slim_int in_context_shape, slim_opaque in_userdata)
{
	switch(self->uBase.fType){
	case SLIM_AWSEVL_TYPE_WINDOW:
		break;
	case SLIM_AWSEVL_TYPE_PANE:
		break;
	case SLIM_AWSEVL_TYPE_PAGEINPUT:
		TBrowser_PageInputSetCursorContextShape(self->uBase.fBrowser, self->uPageInput.fPane, self->uPageInput.fPix, in_context_shape, in_userdata);
		break;
	case SLIM_AWSEVL_TYPE_EMBED:
		TBrowser_EmbedSetCursorContextShape(self->uBase.fBrowser, self->uEmbedWindow.fPane, self->uEmbedWindow.fPix, in_context_shape, in_userdata);
		break;
	}
}

/*
 * AWSEvent initializer
 */

SLIM_API slim_bool
TAWSEvent_InitKeyEventWithParam(TAWSEvent *self, slim_int in_type, slim_int in_key_code, slim_int in_key_char, slim_int in_modifiers, slim_pix in_param_pix)
{
	slim_memset(self, 0, sizeof(TAWSEvent));
	self->fType = in_type;
	self->fKeyCode = in_key_code;
	self->fKeyChar = in_key_char;
	self->fModifiers = in_modifiers;
	self->fOptionIndex = -1;
	self->fAWSOptGroup = slim_nil;
	self->fParamHolderPix = in_param_pix;
	return slim_true;
}

SLIM_API slim_bool
TAWSEvent_InitMouseEventWithParam(TAWSEvent *self, slim_int in_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_button, slim_pix in_param_pix)
{
	slim_memset(self, 0, sizeof(TAWSEvent));
	self->fType = in_type;
	self->fX = in_x;
	self->fY = in_y;
	self->fModifiers = in_modifiers;
	self->fButton = in_button;
	self->fWheelDelta = 0;
	self->fDetail = 0;
	self->fOptionIndex = -1;
	self->fAWSOptGroup = slim_nil;
	self->fParamHolderPix = in_param_pix;
	return slim_true;
}

slim_bool
TAWSEvent_InitMouseEventWithParam2(TAWSEvent *self, slim_int in_type, slim_int in_x, slim_int in_y, slim_int in_modifiers, slim_int in_button, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	slim_memset(self, 0, sizeof(TAWSEvent));
	self->fType = in_type;
	self->fX = in_x;
	self->fY = in_y;
	self->fModifiers = in_modifiers;
	self->fButton = in_button;
	self->fWheelDelta = in_wheel_delta;
	self->fDetail = in_detail;
	self->fOptionIndex = -1;
	self->fAWSOptGroup = slim_nil;
	self->fParamHolderPix = in_param_pix;
	return slim_true;
}
