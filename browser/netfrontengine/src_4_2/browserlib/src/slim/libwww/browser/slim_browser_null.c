/*
	slim_browser_null.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_PLATE
#include <slim/libplate.h>
#endif

/* variable */

static SLIM_ROM slim_int gSlim_NullBrowser_AWSWindow = 1;
static SLIM_ROM slim_int gSlim_NullBrowser_AWSSplitter = 1;
static SLIM_ROM slim_int gSlim_NullBrowser_AWSPane[16] = {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};

static SLIM_ROM slim_int gSlim_NullBrowser_DrowContext = 1;

/* function */

static slim_bool
GetButtonLabel(slim_int in_type, slim_int in_charset, slim_char **out_s, slim_int *out_len)
{
	return slim_false;
}

static TAWSFont
FindFont(TAWSPane in_pane, TFontDatabaseFont *in_db_font, slim_int in_actual_size,
	slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	/* never called */
	SLIM_ASSERT(slim_false);
	return 0;
}

static void
ForgetFont(TAWSFont in_font)
{
	/* should do noting */
}

static void
GetFontMetricsInfo(TAWSPane in_pane, TAWSFont in_font, TFontMetricsInfo *out_met)
{
	out_met->fAscent = 1;
	out_met->fDescent = 0;
	out_met->fHeight = 1;
	out_met->fXHeight = 1;
	out_met->fLineHeight = 1;
}

static slim_bool
GetFontCharWidthInfo(TAWSPane in_pane, TAWSFont in_font, slim_int in_charset, TFontCharWidthInfo *out_info)
{
	/* never called */
	SLIM_ASSERT(slim_false);
	return slim_true;
}

static slim_int
GetCharsWidth(TAWSPane in_pane, TAWSFont in_font, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	return 1;
}

static void
GetSymbolMarkerMetrics(TAWSPane in_pane, TAWSFont in_font, slim_int in_symbol,
	slim_int *out_width, slim_int *out_ascent, slim_int *out_descent)
{
	*out_width = 1; *out_ascent = 1; *out_descent = 0;
}


static TAWSDrawContext
GetDrawContext(TAWSPane in_pane, TRect *in_r)
{
	return (TAWSDrawContext)&gSlim_NullBrowser_DrowContext;
}

static void
ReleaseDrawContext(TAWSPane in_pane, TAWSDrawContext in_dc)
{
}

static void
DrawText(TAWSPane in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
}

static void
FillRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
}

static void
BitBlt(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,
		TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
}

static void
TilePixelMap(TAWSPane in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
}

static void
DrawBorder(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r,
	TColor *in_color, slim_int *in_style)
{
}

static void
DrawSymbolMarker(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSFont in_font,
	slim_int in_symbol, TRect *in_r, TColor in_color)
{
}

static void
DrawFocusOutline(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_size)
{
}

#ifdef SLIM_CONFIG_DEBUG
static void
FrameRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_thick, TColor in_color)
{
}
#endif

static void
InvalRect(TAWSPane in_pane, TRect *in_r)
{
}

static void
UpdatePane(TAWSPane in_pane)
{
}

static void
GetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *out_r)
{
	TRect_SetXYWH(out_r, 0, 0, 640, 480);
}

static void
SetClipRect(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r)
{
}

static void
ShowPaneScroll(TAWSPane in_pane, slim_int in_which, slim_bool in_show)
{
}

static void
SetPaneScrollPos(TAWSPane in_pane, slim_int in_which, slim_int in_start, slim_int in_len, slim_int in_denom)
{
}

static void
ScrollPane(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
}

static void
CopyArea(TAWSPane in_pane, TAWSDrawContext in_dc, TRect *in_r, slim_int in_dx, slim_int in_dy)
{
}

static void
SetPaneTitle(TAWSPane in_pane, TString in_title, slim_int in_charset)
{
}

static void
SetBrowserPane(TAWSPane in_aws_pane, TBrowserPane *in_browser_pane)
{
}

static void
GetPaneGeometry(TAWSPane in_pane, slim_int *out_width, slim_int *out_height)
{
	*out_width = 640; *out_height = 480;
}

static void
GetPaneScrollBarSize(TAWSPane in_pane, slim_int *out_vscrollbar_width, slim_int *out_hscrollbar_height)
{
	*out_vscrollbar_width = *out_hscrollbar_height = 0;
}

static slim_bool
GetPanePosition(TAWSPane in_pane, TAWSPane in_base_pane, slim_int in_flag,
				slim_int *out_x, slim_int *out_y)
{
	return slim_false;
}

static slim_bool
NewSplitPane(TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_base_pane,
			 TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	*out_pane = (TAWSPane)1;
	if (out_splitter != slim_nil)
		*out_splitter = (TAWSSplitter)1;
	return slim_true;
}

static slim_bool
ApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane,
					TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane)
{
	return slim_true;
}

static void
CancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane)
{
}

static void
DeleteSplitPane(TAWSSplitter in_splitter, TAWSPane in_pane)
{
}

static void
SetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
{
}

static slim_bool
SelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane,
		   TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select)
{
	return slim_false;
}

static slim_bool
NewInsidePane(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane,
	TRect *in_r, TAWSSplitter *out_splitter, TAWSPane *out_pane)
{
	*out_splitter = (TAWSSplitter)1;
	*out_pane = (TAWSPane)1;
	return slim_true;
}

static void
DeleteInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane)
{
}

static void
ShowInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, TAWSDrawContext in_dc, slim_bool in_show)
{
}

static void
MoveInsidePaneTo(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_x, slim_int in_y)
{
}

static void
ResizeInsidePane(TAWSSplitter in_splitter, TAWSPane in_pane, slim_int in_width, slim_int in_height)
{
}

static slim_bool
ChangeChildPaneType(TAWSSplitter in_base_splitter, TAWSPane in_base_pane,
	TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_inside_pane)
{
	return slim_true;
}

static TAWSControl
NewControl(TAWSControlInfo *in_info)
{
	return (TAWSControl)1;
}

static void
DeleteControl(TAWSPane in_pane, TAWSControl in_control, slim_int in_type)
{
}

static slim_bool
SetControlValue(TAWSControl in_control, TPageInputValue *in_value)
{
	return slim_true;
}

static slim_bool
GetControlValue(TAWSControl in_control, TPageInputValue *out_value)
{
	/* GetControlValue needs string creation */
	return slim_false;
}

static void
ShowControl(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSControl in_control, slim_int in_type, slim_bool in_show)
{
}

static void
MoveControlTo(TAWSPane in_pane, TAWSControl in_control, slim_int in_type, slim_int in_x, slim_int in_y)
{
}

static void
EnterControlEdit(TAWSPane in_pane, TAWSControl in_control)
{
}

static void
NotifyFocus(TAWSWindow in_focused_window, TAWSPane in_focused_pane, TAWSControl in_focused_control,
			TAWSWindow in_blur_window, TAWSPane in_blur_pane, TAWSControl in_blur_control)
{
}

static slim_bool
AddSelectItem(TAWSControl in_control, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info)
{
	return slim_true;
}

static slim_bool
RemoveSelectItem(TAWSControl in_control, slim_pix in_page_input_pix, slim_int in_index)
{
	return slim_true;
}

static slim_bool
AddOptGroup(TAWSControl in_select, TAWSControlInfo *in_info, TAWSNextSelectItemInfo *in_next_info, slim_opaque *out_awsoptgroup)
{
	*out_awsoptgroup = slim_nil;
	return slim_true;
}

static slim_bool
RemoveOptGroup(TAWSControl in_select, slim_pix in_page_input_pix, slim_opaque in_awsoptgroup)
{
	return slim_true;
}

static TAWSWindow
NewWindow(slim_char *in_features, TBrowserWindow** out_window)
{
	/* never called */
	SLIM_ASSERT(slim_false);
	return 0;
}

static void
DeleteWindow(TAWSWindow in_window)
{
	/* never called */
	SLIM_ASSERT(slim_false);
}

static slim_bool
WMLDoButtonAdd(TAWSPane in_pane, slim_char *in_s, slim_int in_l, slim_int in_charset, slim_int in_type,
			   slim_bool in_option, slim_pix in_pix)
{
	return slim_true;
}

static void
WMLDoButtonRemoveAll(TAWSPane in_pane)
{
}

#ifdef STB_PATCHES_ST20
#ifdef SLIM_CONFIG_DEBUG
void
NotifyElement(TAWSPane in_pane, slim_pix in_pix);
#else
static void
NotifyElement(TAWSPane in_pane, slim_pix in_pix)
{
}
#endif
#else /* STB_PATCHES_ST20 */

#ifdef SLIM_CONFIG_USE_HBBTV
#ifdef STB_PATCHES_HBBTV_NF353_COMPAT
static void
NotifyElement(TBrowserPane *in_pane, slim_pix in_pix)
{
}
#else
void NotifyElement(TBrowserPane *in_pane, slim_pix in_pix);
#endif

static void
WavePWS_NotifyElement(TAWSPane in_pane, slim_pix in_pix)
{
    /*Ugh: ugly cast*/
	NotifyElement( (TBrowserPane *)in_pane, in_pix);
}
#else /* SLIM_CONFIG_USE_HBBTV */
#ifdef SLIM_CONFIG_DEBUG
static void
NotifyElement(TAWSPane in_pane, slim_pix in_pix)
{
}
#endif /* SLIM_CONFIG_DEBUG */
#endif /* SLIM_CONFIG_USE_HBBTV */
#endif /* STB_PATCHES_ST20 */


static TAWSEmbedWindow
NewEmbedWindow(TAWSPane in_pane, slim_int in_width, slim_int in_height, TBrowserPane *in_browser_pane,
	slim_pix in_pix, TAWSEmbedInfo *inout_info)
{
	return slim_nil;
}

static void
MoveEmbedWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_x, slim_int in_y)
{
}

static void
ShowEmbedWindow(TAWSPane in_pane, TAWSDrawContext in_dc, TAWSEmbedWindow in_embed_window, slim_bool in_show)
{
}

static void
ResizeEmbedWindow(TAWSPane in_pane, TAWSEmbedWindow in_embed_window, slim_int in_width, slim_int in_height)
{
}

static void
DeleteEmbedWindow(TAWSEmbedWindow in_embed_window)
{
}

static void
EmbedRequestNativeFocus(TAWSPane in_pane, TAWSEmbedWindow in_embed_window)
{
}

static TAWSFont
EmbedFindFont(TAWSEmbedWindow in_window, TFontDatabaseFont *in_db_font, slim_int in_actual_size,
	slim_char *in_font_family, TFontStyle *in_font_style, slim_int in_charset)
{
	return 0;
}

static void
EmbedForgetFont(TAWSFont in_font)
{
}

static void
EmbedDrawText(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, slim_char *in_s, slim_int in_len, TDrawTextInfo *in_info)
{
}

static void
EmbedFillRect(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TRect *in_r, TColor in_color)
{
}

static void
EmbedBitBlt(TAWSEmbedWindow in_pane, TAWSDrawContext in_dc, TWWWPixelMap *in_pixmap,
	TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
}

static slim_char *
AllocTmpFilename(void)
{
	return slim_nil;
}

static void
FreeTmpFilename(slim_char *in_filename)
{
}

/* dummy AWS instance */

#ifdef SLIM_CONFIG_USE_PLATE
static void
Browser_SetDummyPWSInterface(TPWSInterface *in_pws_if)
{
	in_pws_if->fFindFontProc = FindFont;
	in_pws_if->fForgetFontProc = ForgetFont;
	in_pws_if->fGetFontMetricsInfoProc = GetFontMetricsInfo;
	in_pws_if->fGetFontCharWidthInfoProc = GetFontCharWidthInfo;
	in_pws_if->fGetCharsWidthProc = GetCharsWidth;
	in_pws_if->fGetDrawContextProc = GetDrawContext;
	in_pws_if->fReleaseDrawContextProc = ReleaseDrawContext;
	in_pws_if->fDrawTextProc = DrawText;
	in_pws_if->fGetPaneGeometryProc = GetPaneGeometry;
	in_pws_if->fGetPaneVirtualGeometryProc = GetPaneGeometry;
	in_pws_if->fGetPanePositionProc = GetPanePosition;
	in_pws_if->fFillRectProc = FillRect;
	in_pws_if->fBitBltProc = BitBlt;
	in_pws_if->fTilePixelMapProc = TilePixelMap;
	in_pws_if->fSetPaneTitleProc = SetPaneTitle;
	in_pws_if->fDrawBorderProc = DrawBorder;
	in_pws_if->fGetClipRectProc = GetClipRect;
	in_pws_if->fSetClipRectProc = SetClipRect;
	in_pws_if->fDrawFocusOutlineProc = DrawFocusOutline;
	in_pws_if->fNotifyFocusProc = NotifyFocus;
	in_pws_if->fGetSymbolMarkerMetricsProc = GetSymbolMarkerMetrics;
	in_pws_if->fDrawSymbolMarkerProc = DrawSymbolMarker;
	in_pws_if->fCopyAreaProc = CopyArea;
}

static void
Browser_SetDummyPWSEmbedInterface(TPWSEmbedInterface *in_pws_embed_if)
{
	in_pws_embed_if->fAllocTmpFilename = AllocTmpFilename;
	in_pws_embed_if->fFreeTmpFilename = FreeTmpFilename;
}

#endif

static void
Browser_SetDummyAWSInterface(TAWSInterface *in_aws_if)
{
	in_aws_if->fGetButtonLabelProc = GetButtonLabel;
	in_aws_if->fFindFontProc = FindFont;
	in_aws_if->fForgetFontProc = ForgetFont;
	in_aws_if->fGetFontMetricsInfoProc = GetFontMetricsInfo;
	in_aws_if->fGetFontCharWidthInfoProc = GetFontCharWidthInfo;
	in_aws_if->fGetCharsWidthProc = GetCharsWidth;
	in_aws_if->fGetDrawContextProc = GetDrawContext;
	in_aws_if->fReleaseDrawContextProc = ReleaseDrawContext;
	in_aws_if->fDrawTextProc = DrawText;
	in_aws_if->fSetBrowserPaneProc = SetBrowserPane;
	in_aws_if->fGetPaneGeometryProc = GetPaneGeometry;
	in_aws_if->fGetPaneVirtualGeometryProc = GetPaneGeometry;
	in_aws_if->fGetPaneScrollBarSizeProc = GetPaneScrollBarSize;
	in_aws_if->fGetPanePositionProc = GetPanePosition;
	in_aws_if->fFillRectProc = FillRect;
	in_aws_if->fBitBltProc = BitBlt;
	in_aws_if->fTilePixelMapProc = TilePixelMap;
	in_aws_if->fInvalRectProc = InvalRect;
	in_aws_if->fUpdatePaneProc = UpdatePane;
	in_aws_if->fNewWindowProc = NewWindow;
	in_aws_if->fDeleteWindowProc = DeleteWindow;
	in_aws_if->fSetPaneTitleProc = SetPaneTitle;
	in_aws_if->fShowPaneScrollProc = ShowPaneScroll;
	in_aws_if->fSetPaneScrollPosProc = SetPaneScrollPos;
	in_aws_if->fNewSplitPaneProc = NewSplitPane;
	in_aws_if->fApplyFrameSetSchemaProc = ApplyFrameSetSchema;
	in_aws_if->fCancelFrameSetSchemaProc = CancelFrameSetSchema;
	in_aws_if->fDeleteSplitPaneProc = DeleteSplitPane;
	in_aws_if->fSelectPaneProc = SelectPane;
	in_aws_if->fNewInsidePaneProc = NewInsidePane;
	in_aws_if->fDeleteInsidePaneProc = DeleteInsidePane;
	in_aws_if->fShowInsidePaneProc = ShowInsidePane;
	in_aws_if->fMoveInsidePaneToProc = MoveInsidePaneTo;
	in_aws_if->fResizeInsidePaneProc = ResizeInsidePane;
	in_aws_if->fChangeChildPaneTypeProc = ChangeChildPaneType;
	in_aws_if->fNewControlProc = NewControl;
	in_aws_if->fSetControlValueProc = SetControlValue;
	in_aws_if->fGetControlValueProc = GetControlValue;
	in_aws_if->fAddSelectItemProc = AddSelectItem;
	in_aws_if->fRemoveSelectItemProc = RemoveSelectItem;
	in_aws_if->fAddSelectItemProc = AddSelectItem;
	in_aws_if->fRemoveSelectItemProc = RemoveSelectItem;
	in_aws_if->fAddOptGroupProc = AddOptGroup;
	in_aws_if->fRemoveOptGroupProc = RemoveOptGroup;
	in_aws_if->fShowControlProc = ShowControl;
	in_aws_if->fMoveControlToProc = MoveControlTo;
	in_aws_if->fDeleteControlProc = DeleteControl;
	in_aws_if->fDrawBorderProc = DrawBorder;
	in_aws_if->fGetClipRectProc = GetClipRect;
	in_aws_if->fSetClipRectProc = SetClipRect;
	in_aws_if->fSetCursorProc = SetCursor;
	in_aws_if->fDrawFocusOutlineProc = DrawFocusOutline;
	in_aws_if->fEnterControlEditProc = EnterControlEdit;
	in_aws_if->fNotifyFocusProc = NotifyFocus;
	in_aws_if->fGetSymbolMarkerMetricsProc = GetSymbolMarkerMetrics;
	in_aws_if->fDrawSymbolMarkerProc = DrawSymbolMarker;
	in_aws_if->fScrollPaneProc = ScrollPane;
	in_aws_if->fCopyAreaProc = CopyArea;
	in_aws_if->fWMLDoButtonAddProc = WMLDoButtonAdd;
	in_aws_if->fWMLDoButtonRemoveAllProc = WMLDoButtonRemoveAll;
#ifdef SLIM_CONFIG_DEBUG
	in_aws_if->fFrameRectProc = FrameRect;
	in_aws_if->fNotifyElementProc = NotifyElement;
#endif
}

static void
Browser_SetDummyAWSEmbedInterface(TAWSEmbedInterface *in_aws_embed_if)
{
	in_aws_embed_if->fNewWindowProc = NewEmbedWindow;	
	in_aws_embed_if->fMoveWindowProc = MoveEmbedWindow;
	in_aws_embed_if->fShowWindowProc = ShowEmbedWindow;
	in_aws_embed_if->fResizeWindowProc = ResizeEmbedWindow;
	in_aws_embed_if->fDeleteWindowProc = DeleteEmbedWindow;
	in_aws_embed_if->fRequestNativeFocusProc = EmbedRequestNativeFocus;
	in_aws_embed_if->fFindFontProc = EmbedFindFont;
	in_aws_embed_if->fForgetFontProc = EmbedForgetFont;
	in_aws_embed_if->fDrawTextProc = EmbedDrawText;
	in_aws_embed_if->fFillRectProc = EmbedFillRect;
	in_aws_embed_if->fBitBltProc = EmbedBitBlt;
	in_aws_embed_if->fInvalRectProc = InvalRect;
	in_aws_embed_if->fUpdateWindowProc = UpdatePane;
	in_aws_embed_if->fAllocTmpFilename = AllocTmpFilename;
	in_aws_embed_if->fFreeTmpFilename = FreeTmpFilename;
}

static slim_bool
TBrowser_NewDummyAWS(TBrowser *self)
{
	TDummyAWSInstance *dummy;
	slim_int i;

	if (self->fDummyAWS) {
		self->fDummyAWS->fRefCount++;
		return slim_true;
	}
	dummy = slim_memory_zeroalloc(sizeof(TDummyAWSInstance));
	if (dummy == slim_nil)
		return slim_false;
	self->fDummyAWS = dummy;

	dummy->fRefCount = 1;
	dummy->fFontMetrics.fAscent = 1;
	dummy->fFontMetrics.fDescent = 1;
	dummy->fFontMetrics.fHeight = 2;
	dummy->fFontMetrics.fXHeight = 1;
	dummy->fFontMetrics.fLineHeight = 2;
	for (i = 0; i < 255; i++)
		dummy->fFontCharWidthInfo.fCharWidth[i] = 1;

	dummy->fFontDatabaseFont.fCharSet = 0;
	dummy->fFontDatabaseFont.fFontFamily = slim_nil;
	dummy->fFontDatabaseFont.fFontSizeMin = 1;
	dummy->fFontDatabaseFont.fFontSizeMax = SLIM_INT_MAX;
	dummy->fFontDatabaseFont.fFontWeightMin = -1;
	dummy->fFontDatabaseFont.fFontWeightMax = 0;
	dummy->fFontDatabaseFont.fFontStretch =
	dummy->fFontDatabaseFont.fFontStyle =
	dummy->fFontDatabaseFont.fFontVariant = slim_nil;
	dummy->fFontDatabaseFont.fFontStretchLen =
	dummy->fFontDatabaseFont.fFontStyleLen =
	dummy->fFontDatabaseFont.fFontVariantLen = 0;
	dummy->fFontDatabaseFont.fAWSFont = (TAWSFont)1;
	dummy->fFontDatabaseFont.fFontMetricsInfo = &dummy->fFontMetrics;
	dummy->fFontDatabaseFont.fFontCharWidthInfo = &dummy->fFontCharWidthInfo;
	dummy->fFontDatabaseFont.fFindFontArg = (slim_opaque)0;

	dummy->fFontDatabase.fFontDBFlag = SLIM_FLAG_NONE;
	dummy->fFontDatabase.fFontSizeNameToValue[0] = 0;
	for (i = 1; i < SLIM_FONT_SIZE_enums; i++)
		dummy->fFontDatabase.fFontSizeNameToValue[i] = 1;
	dummy->fFontDatabase.fI18NFontList = slim_nil;
	dummy->fFontDatabase.fI18NFontListLen = 0;
	dummy->fFontDatabase.fFontList = &dummy->fFontDatabaseFont;
	dummy->fFontDatabase.fFontListLen = 1;

#ifdef SLIM_CONFIG_USE_PLATE
	{
		TPWSInterface *pwsif;
		TPWSEmbedInterface *pwseif;

		/* for warning reduction... wasted later */
		Browser_SetDummyAWSInterface(&dummy->fAWSIF);
		Browser_SetDummyAWSEmbedInterface(&dummy->fAWSEmbedInterface);

		pwsif = slim_memory_zeroalloc(sizeof(*pwsif));
		if (!pwsif) {
			slim_memory_free(dummy);
			self->fDummyAWS = slim_nil;
			return slim_false;
		}
		pwseif = slim_memory_zeroalloc(sizeof(*pwseif));
		if (!pwseif) {
			slim_memory_free(pwsif);
			slim_memory_free(dummy);
			self->fDummyAWS = slim_nil;
			return slim_false;
		}
		dummy->fPWSInterface = (slim_opaque)pwsif;
		dummy->fPWSEmbedInterface = (slim_opaque)pwseif;

		pwsif->fDeviceCaps.fColorDepth = 16;
		pwsif->fDeviceCaps.fPixelDepth = 16;
		pwsif->fFontDatabase = &dummy->fFontDatabase;
		Browser_SetDummyPWSInterface(pwsif);
		Browser_SetDummyPWSEmbedInterface(pwseif);

#ifdef STB_EXT_OFFSCREEN
		TPWSGlobalContext_SetPWSInterfaceX(self->fPlateGlobalContext, SLIM_AWS_DEVICE_NULL, pwsif, pwseif, (TPWSOffScreenInterface *)&cSlim_ExtPWSOffScreenInterface);
#else
		TPWSGlobalContext_SetPWSInterfaceX(self->fPlateGlobalContext, SLIM_AWS_DEVICE_NULL, pwsif, pwseif, slim_nil);
#endif
		TPWSGlobalContext_BindInterfaceX(self->fPlateGlobalContext, SLIM_AWS_DEVICE_NULL);
	}
#else
	{
		TAWSInterface *awsif;
		TAWSEmbedInterface *awseif;

		awsif = &dummy->fAWSIF;
		awseif = &dummy->fAWSEmbedInterface;
		TAWSInterface_Init(awsif);
		TAWSEmbedInterface_Init(awseif);

		awsif->fDeviceCaps.fColorDepth = 16;
		awsif->fDeviceCaps.fPixelDepth = 16;
		awsif->fFontDatabase = &dummy->fFontDatabase;
		Browser_SetDummyAWSInterface(awsif);
		Browser_SetDummyAWSEmbedInterface(awseif);

		self->fAWSInterface[SLIM_AWS_DEVICE_NULL] = awsif;
		self->fAWSEmbedInterface[SLIM_AWS_DEVICE_NULL] = awseif;
	}
#endif

	return slim_true;
}

static void
TBrowser_DeleteDummyAWS(TBrowser *self)
{
	TDummyAWSInstance *dummy;

	dummy = self->fDummyAWS;
	SLIM_ASSERT(dummy != slim_nil);

	if (dummy) {
		dummy->fRefCount--;
		if (dummy->fRefCount <= 0) {
			SLIM_ASSERT(dummy->fRefCount == 0);
#ifdef SLIM_CONFIG_USE_PLATE
			if (dummy->fPWSInterface) {
				slim_memory_free(dummy->fPWSInterface);
			}
			if (dummy->fPWSEmbedInterface) {
				slim_memory_free(dummy->fPWSEmbedInterface);
			}
#endif
			slim_memory_free(dummy);

			self->fDummyAWS = slim_nil;
			self->fAWSInterface[SLIM_AWS_DEVICE_NULL] = slim_nil;
			self->fAWSEmbedInterface[SLIM_AWS_DEVICE_NULL] = slim_nil;
		}
	}
}

/* API */

void
TBrowser_NullBrowserInit(TBrowser *self)
{
	self->fDummyAWS = slim_nil;
	self->fAWSInterface[SLIM_AWS_DEVICE_NULL] = slim_nil;
	self->fAWSEmbedInterface[SLIM_AWS_DEVICE_NULL] = slim_nil;
}

void
TBrowser_NullBrowserFin(TBrowser *self)
{
	TDummyAWSInstance *dummy;

	dummy = self->fDummyAWS;
	if (dummy) {
#ifdef SLIM_CONFIG_USE_PLATE
		if (dummy->fPWSInterface) {
			slim_memory_free(dummy->fPWSInterface);
		}
		if (dummy->fPWSEmbedInterface) {
			slim_memory_free(dummy->fPWSEmbedInterface);
		}
#endif
		slim_memory_free(dummy);
	}
	TBrowser_NullBrowserInit(self);
}

TBrowserWindow *
TBrowser_NewNullWindow(TBrowser *self)
{
	TBrowserWindow *window;

	if (!TBrowser_NewDummyAWS(self))
		return slim_nil;
	window = BrowserWindow_New(&self->fBrowserWindowClass, self,
			(TAWSWindow)&gSlim_NullBrowser_AWSWindow,
			(TAWSSplitter)&gSlim_NullBrowser_AWSSplitter,
			(TAWSPane)&gSlim_NullBrowser_AWSPane[0],
			slim_nil,
			SLIM_AWS_DEVICE_NULL);
	if (window == slim_nil) {
		TBrowser_DeleteDummyAWS(self);
		return slim_nil;
	}
	return window;
}

void
TBrowser_DeleteNullWindow(TBrowser *self, TBrowserWindow *in_window)
{
	slim_bool null_device;

	null_device = (in_window->fAWSInterface == self->fAWSInterface[SLIM_AWS_DEVICE_NULL]);
	TBrowserWindow_Abort(in_window, SLIM_PANE_ABORT_ALL);
	TBrowserWindow_Delete(in_window);
	if (null_device)
		TBrowser_DeleteDummyAWS(self);
}

slim_int
TBrowser_SetNullWindowLocationX(TBrowser *self, TBrowserWindow *in_window,
								slim_int in_method, slim_char *in_url, slim_int in_len,
								TURLString in_referer, slim_int in_charset, TPostData in_post_data, slim_int in_by)
{
	TBrowserPane *pane;
	slim_int chset, err, url_charset;
	TURLString url;
	TContentRequest req;
	slim_bool ok;

	if (in_len < 0)
		in_len = slim_strlen(in_url);

	if (!in_window)
		return SLIM_E_GENERIC;
	pane = TBrowserWindow_RootPane(in_window);
	if (!pane)
		return SLIM_E_GENERIC;

	if (in_charset == SLIM_CHARSET_UNKNOWN) {
		/* Ugh! needs charset. */
		chset = LangSetInfo_GetArchCharSet(self->fI18NConverterClass.fArchLangSet);
	} else {
		chset = in_charset;
	}

	url_charset = chset;
	if(CharSetInfo_GetLangSet(url_charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		url_charset = SLIM_CHARSET_UTF_8;
	}

	err = URLString_MakeEscapedAbsURL(slim_nil, in_url, slim_strlen(in_url), chset, url_charset,
		&self->fURLSchemeInfoClass, &url, &url_charset);
	if (err != SLIM_E_OK)
		return err;
	err = TContentRequest_I18NInitializeUS(&req, &self->fContentClass, in_by, in_method, in_referer, url, url_charset, slim_nil);
	TURLString_Delete(url);

	if (err != SLIM_E_OK)
		return err;

	if (in_method == SLIM_CONTENT_METHOD_POST) {
		if (!TContentRequest_SetPostData(&req, in_post_data)) {
			TContentRequest_Finalize(&req);
			return SLIM_E_NOMEM;
		}
	}
	if (req.fSchemeID == SLIM_URL_SCHEME_UNKNOWN) {
		TContentRequest_Finalize(&req);
		return SLIM_E_GENERIC;
	}
	ok = TBrowserPane_SetLocation(pane, slim_nil, &req);
	TContentRequest_Finalize(&req);
	return (ok ? SLIM_E_OK : SLIM_E_NOMEM);
}

slim_int
TBrowser_NullWindowProgress(TBrowser *self, TBrowserWindow *in_window, TBrowserCommandHandler *in_handler)
{
	TBrowserCommand *cmd;
	slim_int min_sleep, sleep, count, err;

	if (TBrowser_CommandNum(self) > 0) {
		cmd = TBrowser_CommandFetch(self, 0);
		SLIM_ASSERT(in_handler != slim_nil);
		err = TBrowserCommandHandler_HandleCommand(in_handler, cmd);
		SLIM_ASSERT(TBrowserCommand_IsTidied(cmd));
		if (!TBrowserCommand_IsTidied(cmd)) {
			TBrowserCommand_Abort(cmd);
			TBrowserCommand_Finalize(cmd);
		}
		switch (err) {
		case SLIM_E_IOSLEEP:
			min_sleep = SLIM_INT_MAX;
			break;
		default:
			min_sleep = 0;
			break;
		}
	} else {
		SLIM_LOG_FUNCENTER(TBrowsere, ContentProgress, self, (""));
		min_sleep = TBrowser_ContentProgress(self, &count);
		SLIM_LOG_FUNCEXIT(("ret=%d count=%d", min_sleep, count));
		if (in_window) {
			SLIM_LOG_FUNCENTER(TBrowser, WindowProgress, self, ("window=%d", in_window));
			sleep = TBrowser_WindowProgress(self, in_window);
			SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
			min_sleep = SLIM_MIN(sleep, min_sleep);
		}
	}
	return min_sleep;
}


/*
 * AutoCrawler
 */

static slim_int
Browser_HandleCommand_Default(TBrowserCommandHandler *in_handler, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TString username, password;

	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		in_reply->uHistoryBackForw.fDoHistoryBackForw = slim_false;
		break;
	case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		in_reply->uConnectDialog.fDoConnect = !TBrowserCommand_ConnectDialog_IsReposting(&in_cmd->u.ConnectDialog);
		break;
	case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		in_reply->uAuthDialog.fConfirmed = slim_false;
		if (in_cmd->u.AuthDialog.fUserName &&
			in_cmd->u.AuthDialog.fPassword &&
			HTTPStream_IsAuthorized(TBrowser_HTTPStreamClass(in_handler->fBrowser),
				in_cmd->u.AuthDialog.fURL, in_cmd->u.AuthDialog.fTarget,
				in_cmd->u.AuthDialog.fProxyHost, in_cmd->u.AuthDialog.fProxyPort,
				&in_cmd->u.AuthDialog.fRealm)) {
			username = String_NewTS(in_cmd->u.AuthDialog.fUserName);
			if (username) {
				password = String_NewTS(in_cmd->u.AuthDialog.fPassword);
				if (password) {
					in_reply->uAuthDialog.fConfirmed = slim_true;
					in_reply->uAuthDialog.fKeepUserName = in_cmd->u.AuthDialog.fKeepUserName;
					in_reply->uAuthDialog.fKeepPassword = in_cmd->u.AuthDialog.fKeepPassword;
					in_reply->uAuthDialog.fUserName = TString_Lock(username);
					in_reply->uAuthDialog.fPassword = TString_Lock(password);
					TBrowser_ReplyToCommand(in_handler->fBrowser, in_cmd, in_reply);
					TString_Unlock(password);
					TString_Unlock(username);
					TString_Delete(username);
					TString_Delete(password);
					return SLIM_E_OK;
				}
				TString_Delete(username);
			}
		}
		break;
	case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
		in_reply->uServerCertConfirmDialog.fConfirmed = slim_true;
		break;
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		in_reply->uStartScript.fAllowStart = slim_true;
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		in_reply->uOpenWindow.fDoRequestContent = slim_false;
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		in_reply->uCloseWindow.fClose = slim_false;
		break;
	default:
		break;
	}
	TBrowser_ReplyToCommand(in_handler->fBrowser, in_cmd, in_reply);
	return SLIM_E_OK;
}

static slim_int
WWWAutoCrawler_HandleCommand_Default(TBrowserCommandHandler *in_handler,
									 TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TWWWAutoCrawler *self;

	self = (TWWWAutoCrawler *)(in_handler->fUserData);
	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
		if (in_cmd->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCDONE)
			TWWWAutoCrawler_SetContentDone(self);
		break;
	case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
		if (in_cmd->u.PaneState.fState == SLIM_BROWSER_PANESTATE_DOCCHANGE
			&& in_cmd->u.PaneState.fPane == self->fNullWindow->fRootPane)
			TWWWAutoCrawler_SetContentChanged(self);
		break;
	default:
		return Browser_HandleCommand_Default(in_handler, in_cmd, in_reply);
	}
	TBrowser_ReplyToCommand(self->fBrowser, in_cmd, in_reply);
	return SLIM_E_OK;
}

SLIM_API slim_bool
TWWWAutoCrawler_Initialize(TWWWAutoCrawler *self, TBrowser *in_browser, slim_int in_cache_mode)
{
	TBrowserWindow *null_window;

	null_window = TBrowser_NewNullWindow(in_browser);
	if (null_window == slim_nil)
		return slim_false;
	if (!TObjectList_Initialize(&self->fList)){
		TBrowser_DeleteNullWindow(self->fBrowser, self->fNullWindow);
		return slim_false;
	}
	self->fBrowser = in_browser;
	self->fNullWindow = null_window;
	self->fCacheModeSave = in_browser->fContentClass.fDefaultCacheMode;
	self->fContentChanged = slim_false;
	self->fContentDone = slim_false;
	self->fSleepTime = 0;
	self->fAutoCrawlerProgressProc = slim_nil;
	self->fCollectAnchors = slim_true;
	TBrowserCommandHandler_Initialize(&self->fDefaultCommandHandler,
		in_browser, WWWAutoCrawler_HandleCommand_Default, (slim_opaque)self);
	self->fCommandHandler = &self->fDefaultCommandHandler;
	if (in_cache_mode != SLIM_CONTENT_CACHE_PAGESAVE && 
		in_cache_mode != SLIM_CONTENT_CACHE_USEDEFAULT &&
		in_cache_mode != SLIM_CONTENT_CACHE_INHERIT)
		in_browser->fContentClass.fDefaultCacheMode = in_cache_mode;
	return slim_true;
}

SLIM_API void
TWWWAutoCrawler_Finalize(TWWWAutoCrawler *self)
{
	slim_pix pix;
	TURLString url;

	TBrowserCommandHandler_Finalize(&self->fDefaultCommandHandler);
	TBrowser_DeleteNullWindow(self->fBrowser, self->fNullWindow);
	if (TObjectList_Length(&self->fList) > 0) {
		pix = TObjectList_First(&self->fList);
		while (pix){
			url = TObjectList_GetItem(&self->fList, pix);
			TURLString_Delete(url);
			pix = TObjectList_Next(&self->fList, pix);
		}
	}
	TObjectList_Finalize(&self->fList);
	self->fBrowser->fContentClass.fDefaultCacheMode = self->fCacheModeSave;
}

SLIM_API void
TWWWAutoCrawler_SetCommandHandler(TWWWAutoCrawler *self, TBrowserCommandHandler *in_handler)
{
	if (in_handler == slim_nil)
		self->fCommandHandler = &self->fDefaultCommandHandler;
	else
		self->fCommandHandler = in_handler;
}

SLIM_API slim_int
TWWWAutoCrawler_SetLocationX(TWWWAutoCrawler *self, slim_int in_method, slim_char *in_url, slim_int in_len,
							 TURLString in_referer, slim_int in_charset, TPostData in_post_data, slim_int in_by)
{
	self->fContentChanged = self->fContentDone = slim_false;
	return TBrowser_SetNullWindowLocationX(self->fBrowser, self->fNullWindow,
		in_method, in_url, in_len, in_referer, in_charset, in_post_data, in_by);
}

SLIM_API slim_int
TWWWAutoCrawler_Progress(TWWWAutoCrawler *self)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *pane, *root;
	TPageDepot *depot;
	slim_int sleep, dir, err;

	if (self->fAutoCrawlerProgressProc) {
		sleep = (*self->fAutoCrawlerProgressProc)(self);
	} else {
		SLIM_LOG_FUNCENTER(TBrowser, NullWindowProgress, self, ("window=", self->fNullWindow));
		sleep = TBrowser_NullWindowProgress(self->fBrowser, self->fNullWindow, self->fCommandHandler);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	}
	SLIM_ASSERT(sleep >= 0);
	self->fSleepTime = sleep;
	if (!self->fContentDone)
		return SLIM_E_WOULDBLOCK;
	if (!self->fContentChanged)
		return SLIM_E_GENERIC;
	if (!(self->fNullWindow->fRootPane->fPageDepot.fFlag | SLIM_DEPOT_STARTED))
		return SLIM_E_GENERIC;

	if (self->fCollectAnchors) {
		/* collect src anchor URLs */
		root = self->fNullWindow->fRootPane;
		if (root) {
			TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
			TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
				if (dir == SLIM_DOWN && pane->fContent) {
					TObjectList *list;
					slim_pix pix, listener_pix, list_pix;
					TPageEventListener *listener;
					TURLString listener_url, list_url, nofragment;
					depot = &pane->fPageDepot;
					list = &self->fList;

					pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
					while (pix){
						listener_pix = TPageDepot_FirstChild(depot, pix);
						while (listener_pix){
							listener = TPageDepot_LockItem(depot, listener_pix);
							nofragment = slim_nil;
							if (listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR) {
								listener_url = listener->uSrcAnchor.fURL;
								if (listener_url) {
									err = TURLString_MakeURLWithoutFragment(listener_url,
										TBrowser_URLSchemeInfoClass(self->fBrowser), &nofragment);
									if (err == SLIM_E_OK) {
										list_pix = TObjectList_First(list);
										while (list_pix) {
											list_url = TObjectList_GetItem(list, list_pix);
											if (TURLString_EqualUS(nofragment, list_url))
												goto next_listener;
											list_pix = TObjectList_Next(list, list_pix);
										}
									}
									if (nofragment) {
										TObjectList_Append(list, nofragment);
										nofragment = slim_nil;
									}
								}
							}
						next_listener:
							if (nofragment)
								TURLString_Delete(nofragment);
							TPageDepot_UnlockItem(depot, listener_pix);
							listener_pix = TPageDepot_NextItem(depot, listener_pix);
						}
						pix = TPageDepot_NextItem(depot, pix);
					}
				}
				TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			}
		}
	}

	return SLIM_E_OK;
}

SLIM_API TBrowserWindow *
TWWWAutoCrawler_BrowserWindow(TWWWAutoCrawler *self)
{
	return self->fNullWindow;
}

#if 0

/*                            */
/* page auto gathering sample */
/*                            */

#include <stdio.h>
void
TBrowser_AutoCrawl(TBrowser *self)
{
	TWWWAutoCrawler crawler;
	slim_int err, len;
	TBrowserPageSaveInfo info;
	FILE *fp;
	slim_byte buf[1024];

	if (!TWWWAutoCrawler_Initialize(&crawler, self))
		return;
	err = TWWWAutoCrawler_SetLocation(&crawler, SLIM_T("http://www.yahoo.co.jp/bin/ryl"), -1);
	if (err != SLIM_E_OK)
		return;
	for (;;){
		SLIM_LOG_FUNCENTER(TWWWAutoCrawler, Progress, &crawler, (""));
		err = TWWWAutoCrawler_Progress(&crawler);
		SLIM_LOG_FUNCEXIT(("ret=%d", err));
		if (err != SLIM_E_WOULDBLOCK)
			break;
	}
	if (err == SLIM_E_OK){
		TBrowser_InitializePageSaveInfo(self, &info);
		err = TBrowser_WindowMakePageSaveInfo(self, TWWWAutoCrawler_BrowserWindow(&crawler), &info);
		if (err == SLIM_E_OK){
			fp = fopen("h:\\work\\ika\\index.htm", "wb");
			for (;;){
				len = TBrowserPageSaveInfo_NormalSerialize(&info, buf, sizeof(buf));
				if (len <= 0)
					break;
				fwrite(buf, 1, len, fp);
			}
			fclose(fp);
		}
		TBrowser_FinalizePageSaveInfo(self, &info);
	}
	TWWWAutoCrawler_Finalize(&crawler);
	return;
}

#endif

/* Ugh!: temp */
SLIM_API slim_int
TBrowser_DownloadProgress(TBrowser *self, TContent in_content, slim_int *out_sleep)
{
	TBrowserCommandHandler handler;
	TBrowserCommand *cmd;
	slim_int result, poll;

	if (TBrowser_CommandNum(self) > 0) {
		TBrowserCommandHandler_Initialize(&handler, self, Browser_HandleCommand_Default, slim_nil);
		cmd = TBrowser_CommandFetch(self, 0);
		result = TBrowserCommandHandler_HandleCommand(&handler, cmd);
		SLIM_ASSERT(TBrowserCommand_IsTidied(cmd));
		if (!TBrowserCommand_IsTidied(cmd)) {
			TBrowserCommand_Abort(cmd);
			TBrowserCommand_Finalize(cmd);
		}
		TBrowserCommandHandler_Finalize(&handler);
		if (result == SLIM_E_IOSLEEP) {
			*out_sleep = SLIM_INT_MAX;
			poll = SLIM_E_IOSLEEP;
		} else {
			*out_sleep = 0;
			poll = SLIM_E_WOULDBLOCK;
		}
	} else {
		SLIM_LOG_FUNCENTER(TContent, Progress, in_content, (""));
		result = TContent_Progress(in_content, out_sleep);
		SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(result), out_sleep));
		if (result == SLIM_POLL_CONTINUE) {
			if (*out_sleep > 0)
				poll = SLIM_E_IOSLEEP;
			else
				poll = SLIM_E_WOULDBLOCK;
		} else {
			poll = SLIM_E_OK;
		}
	}
	return poll;
}
