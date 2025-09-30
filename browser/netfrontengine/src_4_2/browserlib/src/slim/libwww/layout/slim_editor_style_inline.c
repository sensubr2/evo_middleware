/*
	slim_editor_style_inline.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#ifdef SLIM_CONFIG_USE_MEDIA
#include <slim/www/npglue.h>
#endif /* SLIM_CONFIG_USE_MEDIA */

static void
PageEditor_ComputeFitLineHeight(TElementStyleClass *in_class, slim_int in_normal_px,
								slim_int *out_px, slim_int *out_ratio_numer, slim_int *out_ratio_denom)
{
	if (in_normal_px >= 0) {
		*out_px = in_normal_px;
		*out_ratio_numer = *out_ratio_denom = -1;
	} else {
		*out_px = -1;
		*out_ratio_numer = in_class->fPreference->fLineHeight[0];
		*out_ratio_denom = in_class->fPreference->fLineHeight[1];
	}
}

void
PageEditor_ComputeMarginX(TElementStyleReader *self, slim_int *out_val, slim_int in_width,
						  slim_bool *out_left_is_auto, slim_int *out_left_flag,
						  slim_bool *out_right_is_auto, slim_int *out_right_flag)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;
	slim_int n;

	/* default is 0 */
	out_val[0] = out_val[1] = out_val[2] = out_val[3] = 0;
	*out_left_is_auto = *out_right_is_auto = slim_false;
	*out_left_flag = *out_right_flag = SLIM_STYLE_TYPE_DEFAULT;
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_MARGIN_TOP) |
								 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_MARGIN_RIGHT) |
								 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_MARGIN_BOTTOM) |
								 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_MARGIN_LEFT))) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;) {
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if ((SLIM_STYLE_NAME_MARGIN_TOP <= tuple->fName)
				&& (tuple->fName <= SLIM_STYLE_NAME_MARGIN_LEFT)) {
				if (tuple->fEnum != SLIM_STYLE_ENUM_ANON) {
					n = 0;
					if (tuple->fEnum == SLIM_STYLE_ENUM_AUTO) {
						switch (tuple->fName) {
						case SLIM_STYLE_NAME_MARGIN_LEFT:
							*out_left_is_auto = slim_true;
							*out_left_flag = tuple->fFlag; /* Ugh!: */
							break;
						case SLIM_STYLE_NAME_MARGIN_RIGHT:
							*out_right_is_auto = slim_true;
							*out_right_flag = tuple->fFlag; /* Ugh!: */
							break;
						default:
							break;
						}
					}
				} else if ((tuple->fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
					n = slim_www_adjust_coord2(tuple->u.Float, in_width, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
				} else {
					n = tuple->u.Integer;
				}
				out_val[tuple->fName - SLIM_STYLE_NAME_MARGIN_TOP] = n;
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
}

static void
TPageEditor_ComputeReplacedMarginPadding(TPageEditor *self, TElementStyleReader *in_reader,
										 TEditorStyle_InlineEx *in_style_ex,
										 slim_int in_cont_width, slim_int in_intrinsic_width,
										 slim_int in_bind_type, slim_pix in_para_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *parent_style_ex;
	TEditorDimensionInfo info;
	slim_int parent_block_align, l_edge, r_edge, left_flag, right_flag;
	slim_pix block_pix, parent_block_pix;
	slim_bool margin_left_is_auto, margin_right_is_auto, dummy;

	PageEditor_ComputeMarginX(in_reader, in_style_ex->fMargin, in_cont_width,
		&margin_left_is_auto, &left_flag, &margin_right_is_auto, &right_flag);
	PageEditor_ComputePadding(in_reader, in_style_ex->fPadding, in_cont_width);
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKPROG:
		break;
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_PROG:
		TPageEditor_RestrictBlockMarginPadding(self, in_reader, slim_nil,
			in_style_ex->fMargin, in_style_ex->fPadding, slim_nil);
		return;
	default:
		/* absolute, float */
		block_pix = TPageEditor_ParentItem(self, in_para_pix);
		block = TPageEditor_LocateItem(self, block_pix);
		TPageEditor_RestrictBlockMarginPadding(self, in_reader, block,
			in_style_ex->fMargin, in_style_ex->fPadding, slim_nil);
		TPageEditor_UnlocateItem(self, block_pix);
		return;
	}

	/* TEditorDimensionInfo is used for resolving margin-left: auto; or margin-right: auto; */
	/* in_style_ex is directly changed to restrict {margin|padding}-{top|bottom} */
	info.fWidth.fEnum = SLIM_STYLE_ENUM_ANON;
	info.fWidth.u.Integer = in_intrinsic_width;
	if (margin_left_is_auto) {
		info.fMargin[SLIM_STYLE_LEFT].fEnum = SLIM_STYLE_ENUM_AUTO;
	} else {
		info.fMargin[SLIM_STYLE_LEFT].fEnum = SLIM_STYLE_ENUM_ANON;
		info.fMargin[SLIM_STYLE_LEFT].u.Integer = in_style_ex->fMargin[SLIM_STYLE_LEFT];
	}
	if (margin_right_is_auto) {
		info.fMargin[SLIM_STYLE_RIGHT].fEnum = SLIM_STYLE_ENUM_AUTO;
	} else {
		info.fMargin[SLIM_STYLE_RIGHT].fEnum = SLIM_STYLE_ENUM_ANON;
		info.fMargin[SLIM_STYLE_RIGHT].u.Integer = in_style_ex->fMargin[SLIM_STYLE_RIGHT];
	}
	info.fBorderWidth[SLIM_STYLE_LEFT].u.Integer = in_style_ex->fBorderWidth[SLIM_STYLE_LEFT];
	info.fBorderWidth[SLIM_STYLE_RIGHT].u.Integer = in_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	info.fPadding[SLIM_STYLE_LEFT].u.Integer = in_style_ex->fPadding[SLIM_STYLE_LEFT];
	info.fPadding[SLIM_STYLE_RIGHT].u.Integer = in_style_ex->fPadding[SLIM_STYLE_RIGHT];

	block_pix = TPageEditor_ParentItem(self, in_para_pix);
	parent_block_pix = TPageEditor_AncestorBlock(self, block_pix); SLIM_ASSERT(parent_block_pix);
	parent_style_ex = TPageEditor_LocateBlockStyleEx(self, parent_block_pix);
	parent_block_align = parent_style_ex->fTextAlign;
	TPageEditor_UnlocateBlockStyleEx(self, parent_block_pix);

	block = TPageEditor_LocateItem(self, block_pix);
	TPageEditor_RestrictBlockMarginPadding(self, in_reader, block, in_style_ex->fMargin, in_style_ex->fPadding, &info);
	TPageEditor_CalcAvailWidth(self, TPageEditor_ParentItem(self, block_pix), block->fRect.fY, &l_edge, &r_edge);
	TPageEditor_ComputeBlockWidthAndMargin(self, block, r_edge - l_edge, parent_block_align, &info, &dummy);
	TPageEditor_UnlocateItem(self, block_pix);

	/* write back {margin|padding}-{left|right} from TEditorDimensionInfo to in_style_ex */
	in_style_ex->fMargin[SLIM_STYLE_LEFT] = info.fMargin[SLIM_STYLE_LEFT].u.Integer;
	in_style_ex->fMargin[SLIM_STYLE_RIGHT] = info.fMargin[SLIM_STYLE_RIGHT].u.Integer;
	in_style_ex->fPadding[SLIM_STYLE_LEFT] = info.fPadding[SLIM_STYLE_LEFT].u.Integer;
	in_style_ex->fPadding[SLIM_STYLE_RIGHT] = info.fPadding[SLIM_STYLE_RIGHT].u.Integer;
}

void
TPageEditor_ContBlockSizeOfAbsolute(TPageEditor *self, slim_pix in_floatbase_pix,
									slim_int *out_w, slim_int *out_h, slim_pix *out_cont_pix)
{
	TPageLayout *layout;
	TEditorItem_Context *ctx;
	TEditorItem_FloatBase *fb;
	TEditorItem_Block *block;
	TEditorItem_Scroll *scroll;
	TEditorStyle_BlockEx *block_style_ex;
	slim_int view_w, view_h, root_w, root_h;
	slim_pix block_pix, scroll_pix;

	layout = TPageEditor_PageLayout(self);
	fb = TPageEditor_LocateItem(self, in_floatbase_pix);
	if (SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(fb)) {
		ctx = TPageEditor_LocateItem(self, self->fContextRoot);
		SLIM_ASSERT(ctx->fFloatBase);
		block_pix = TPageEditor_FirstChild(self, ctx->fFloatBase);
		TPageEditor_UnlocateItem(self, self->fContextRoot);
		SLIM_ASSERT(block_pix);
		if (self->fClass->fContBlockSizeOfFixedProc) {
			(*self->fClass->fContBlockSizeOfFixedProc)(self, out_w, out_h);
		} else {
			view_w = TPageLayout_ViewPortWidth(layout);
			view_h = TPageLayout_ViewPortHeight(layout);
			root_w = TPageLayout_RootBlockWidth(layout);
			root_h = TPageLayout_RootBlockHeight(layout);
			*out_w = SLIM_MIN(view_w, root_w);
			*out_h = SLIM_MIN(view_h, root_h);
		}
	} else {
		block_pix = fb->fCoordRelativeTo;
		SLIM_ASSERT(block_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		block = TPageEditor_LocateItem(self, block_pix);
		if (block->fBlockType == SLIM_EDITOR_BOX_ROOT) {
			*out_w = TPageLayout_RootBlockWidth(layout);
			*out_h = TPageLayout_RootBlockHeight(layout);
		} else if ((block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) == SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
			block_style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
			*out_w = block->fRect.fWidth
				- block_style_ex->fBorderWidth[SLIM_STYLE_LEFT]
				- block_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
			*out_h = block->fRect.fHeight
				- block_style_ex->fBorderWidth[SLIM_STYLE_TOP]
				- block_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
			TPageEditor_UnlocateBlockStyleEx(self, block_pix);
		} else {
			scroll_pix = TPageEditor_LastChild(self, block_pix);
			scroll = TPageEditor_LocateItem(self, scroll_pix);
			*out_w = scroll->fClientRect.fWidth;
			*out_h = scroll->fClientRect.fHeight;
			TPageEditor_UnlocateItem(self, scroll_pix);
		}
		TPageEditor_UnlocateItem(self, block_pix);
	}
	TPageEditor_UnlocateItem(self, in_floatbase_pix);
	if (*out_w < 0)
		*out_w = 0;
	if (*out_h < 0)
		*out_h = 0;
	if (out_cont_pix)
		*out_cont_pix = block_pix;
}

/* API */
void
TPageEditor_ContainingBlockSize(TPageEditor *self, slim_pix in_element_pix, slim_int *out_w, slim_int *out_h,
		slim_pix *out_cont_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	slim_pix fb_pix, block_pix;

	element = TPageEditor_LocateItem(self, in_element_pix);
	switch (element->fBindType) {
	case SLIM_EDITOR_BIND_BLOCK:
	case SLIM_EDITOR_BIND_INLINE:
	case SLIM_EDITOR_BIND_FLOATBLOCK:
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_INLINEBLOCK:
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_PROG:
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKPROG:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_FLOATPROG:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		block_pix = TPageEditor_AncestorContBlock(self, in_element_pix, out_w, out_h);
		if (out_cont_pix)
			*out_cont_pix = block_pix;
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
		inline_item = TPageEditor_LocateItem(self, element->fBox);
		fb_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
		fb_pix = TPageEditor_ParentItem(self, fb_pix);
		fb_pix = TPageEditor_ParentItem(self, fb_pix);
		TPageEditor_ContBlockSizeOfAbsolute(self, fb_pix, out_w, out_h, out_cont_pix);
		TPageEditor_UnlocateItem(self, element->fBox);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
		fb_pix = TPageEditor_AncestorFloatBase(self, element->fBox);
		fb_pix = TPageEditor_ParentItem(self, fb_pix);
		fb_pix = TPageEditor_ParentItem(self, fb_pix);
		fb_pix = TPageEditor_ParentItem(self, fb_pix);
		TPageEditor_ContBlockSizeOfAbsolute(self, fb_pix, out_w, out_h, out_cont_pix);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		fb_pix = TPageEditor_AncestorFloatBase(self, element->fBox);
		TPageEditor_ContBlockSizeOfAbsolute(self, fb_pix, out_w, out_h, out_cont_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		*out_w = -1; *out_h = -1;	/* Ugh!: for safety */
		if (out_cont_pix)
			*out_cont_pix = slim_pix_nil;
	}
	TPageEditor_UnlocateItem(self, in_element_pix);
}

static void
TPageEditor_ComputeInlineRelOffset(TPageEditor *self, TElementStyleReader *in_reader,
		TEditorItem_Inline *in_inline_item, TEditorStyle_InlineEx *in_style_ex, slim_int in_cont_w, slim_int in_cont_h)
{
	slim_int offset, unit;

	in_style_ex->fRelX = 0; in_style_ex->fRelY = 0;
	if (in_inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE) {
		offset = TElementStyleReader_OffsetX(in_reader, &unit);
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			if (in_cont_w >= 0) {
				in_style_ex->fRelX = slim_www_adjust_coord2(
					offset, in_cont_w, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
			}
		} else {
			in_style_ex->fRelX = offset;
		}
		offset = TElementStyleReader_OffsetY(in_reader, &unit);
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			if (in_cont_h >= 0) {
				in_style_ex->fRelY = slim_www_adjust_coord2(
					offset, in_cont_h, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
			}
		} else {
			in_style_ex->fRelY = offset;
		}
	}
}

slim_bool
TPageEditor_ComputeAnonInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_pix in_inline_pix)
{
	TEditorItem_Element *element, *parent_element;
	TEditorItem_Inline *inline_item, *parent_inline;
	TPageFont *page_font;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TEditorStyle_InlineDisplayEx disp_style_ex, *p_disp_style_ex, *parent_disp_style_ex, *table_parent_disp_style_ex;
	TPageDepot *depot;
	TElementStyleReader reader;
	TColor line_color, bg_color;
	slim_pix parent_element_pix, parent_inline_pix, page_font_pix, table_parent_element_pix, table_parent_inline_pix;
	slim_int numer, denom, text_decor, mask;
	slim_bool line_color_specified;

	depot = TPageEditor_PageDepot(self);
	style_class = TPageEditor_ElementStyleClass(self);
	element = TPageEditor_LockItem(self, in_element_pix);
	inline_item = TPageEditor_LockItem(self, in_inline_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Locate(&reader, cur_style, style_class);

	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);
	page_font_pix = TElementStyleReader_PageFont(&reader);
	
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
		PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
			&p_style_ex->fLineHeight, &numer, &denom);
	} else {
		TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
			&p_style_ex->fLineHeight, &numer, &denom);
	}
	if (p_style_ex->fLineHeight == -1) {
		if (page_font->fFontMetricsInfo.fHeight >= 0) {
			p_style_ex->fLineHeight = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
		} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
			p_style_ex->fLineHeight = slim_www_adjust_coord2(
				SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
				SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
		} else {
			p_style_ex->fLineHeight = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
		}
	}
	p_style_ex->fPageFont = page_font_pix;
	p_style_ex->fAWSFont = page_font->fAWSFont;
	p_style_ex->fAscent = page_font->fFontMetricsInfo.fAscent;
	p_style_ex->fDescent = page_font->fFontMetricsInfo.fDescent;
	p_style_ex->fV = -page_font->fFontMetricsInfo.fAscent;
	if (page_font->fFontMetricsInfo.fHeight >= 0) {
		p_style_ex->fV -= (p_style_ex->fLineHeight - page_font->fFontMetricsInfo.fHeight) / 2;
	} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
		p_style_ex->fV -= (p_style_ex->fLineHeight -
			SLIM_DECIMAL_FIXED_POINT_INT((slim_decimal_fixed_point)page_font->fActualSize)) / 2;
	} else {
		p_style_ex->fV -= (p_style_ex->fLineHeight - (slim_int)page_font->fActualSize) / 2;
	}
	TPageDepot_UnlocateItem(depot, page_font_pix);
	
	inline_item->fDisplayStyle.fColor = TElementStyleReader_Color(&reader);
	inline_item->fDisplayStyle.fTextDecor = TElementStyleReader_TextDecoration(&reader);
	line_color_specified = TElementStyleReader_LineColor(&reader, &line_color);
	if (inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_UNDERLINE)
		inline_item->fDisplayStyle.fUnderlineColor = inline_item->fDisplayStyle.fColor;
	else
		inline_item->fDisplayStyle.fUnderlineColor = SLIM_COLOR_TRANSPARENT;

	p_style_ex->fWhiteSpace = TElementStyleReader_WhiteSpace(&reader);
	p_style_ex->fLetterSpacing = TElementStyleReader_LetterSpacing(&reader);
	p_style_ex->fWordSpacing = TElementStyleReader_WordSpacing(&reader);
	p_style_ex->fDirection = TElementStyleReader_Direction(&reader);
	p_style_ex->fTextTransform = TElementStyleReader_TextTransform(&reader);
	/* CSS unicode-bidi property is not inherited. */
	p_style_ex->fUnicodeBidi = SLIM_STYLE_ENUM_NORMAL;

	/* display style ex */
	p_disp_style_ex = TPageEditor_CopyInlineDisplayStyleEx(self, inline_item->fDisplayStyleEx, &disp_style_ex);
	bg_color = TElementStyleReader_BackgroundColor(&reader);
	p_disp_style_ex->fBackgroundAttachment = SLIM_STYLE_ENUM_SCROLL;
	p_disp_style_ex->fBackgroundColor = SLIM_COLOR_TRANSPARENT;
	p_disp_style_ex->fBackgroundImage = slim_pix_nil;
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] = 0;
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] = 0;
	p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X] = SLIM_STYLE_UNIT_PX;
	p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y] = SLIM_STYLE_UNIT_PX;
	p_disp_style_ex->fBackgroundRepeat = SLIM_STYLE_ENUM_REPEAT;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_TOP] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_RIGHT] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_BOTTOM] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_LEFT] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_NONE;
	if (inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_OVERLINE)
		p_disp_style_ex->fOverlineColor = inline_item->fDisplayStyle.fColor;
	else
		p_disp_style_ex->fOverlineColor = SLIM_COLOR_TRANSPARENT;
	if (inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_LINETHROUGH)
		p_disp_style_ex->fLineThroughColor = inline_item->fDisplayStyle.fColor;
	else
		p_disp_style_ex->fLineThroughColor = SLIM_COLOR_TRANSPARENT;
	p_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	TElementStyleReader_Unlocate(&reader);

	if ((self->fClass->fFlag & SLIM_DEPOT_ENABLE_DYNPSEUDOCLASS) &&
		inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED)
		mask = ~(SLIM_STYLE_TEXTDECOR_FOCUSED|SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED);
	else
		mask = ~SLIM_STYLE_TEXTDECOR_NONE;
	if (TPageEditor_HTMLQuirksMode(self)) {
		switch (element->fBindType) {
		case SLIM_EDITOR_BIND_TABLE:
		case SLIM_EDITOR_BIND_INLINETABLE:
		case SLIM_EDITOR_BIND_FLOATTABLE:
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			mask &= ~(SLIM_STYLE_TEXTDECOR_UNDERLINE | SLIM_STYLE_TEXTDECOR_OVERLINE
						| SLIM_STYLE_TEXTDECOR_LINETHROUGH | SLIM_STYLE_TEXTDECOR_BLINK);
			break;
		default:
			break;
		}
	} else {
		switch (element->fBindType) {
		case SLIM_EDITOR_BIND_BLOCK:
		case SLIM_EDITOR_BIND_TCELL:
		case SLIM_EDITOR_BIND_TABLE:
		case SLIM_EDITOR_BIND_TCAPTION:
		case SLIM_EDITOR_BIND_MARQUEE:
		case SLIM_EDITOR_BIND_SCROLL:
			break;
		default:
			mask &= ~(SLIM_STYLE_TEXTDECOR_UNDERLINE | SLIM_STYLE_TEXTDECOR_OVERLINE
						| SLIM_STYLE_TEXTDECOR_LINETHROUGH | SLIM_STYLE_TEXTDECOR_BLINK);
			break;
		}
	}

	parent_element_pix = TEditorItem_ParentItem(element);
	TPageEditor_ElementSelfOrAncestorBlock(self, parent_element_pix, &parent_inline_pix);
		/* Ugh!: text-decoration of tbody, trow, tcol, tcolgroup should not be skipped */
	if (parent_inline_pix) {
		parent_inline = TPageEditor_LocateItem(self, parent_inline_pix);
		parent_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, parent_inline_pix);
		if (bg_color == SLIM_COLOR_TRANSPARENT) {
			p_disp_style_ex->fOpaqueBGColor = parent_disp_style_ex->fOpaqueBGColor;
			if (element->fBindType == SLIM_EDITOR_BIND_TCAPTION) {
				parent_element = TPageEditor_LocateItem(self, parent_element_pix);
				table_parent_element_pix = TEditorItem_ParentItem(parent_element);
				if (table_parent_element_pix != slim_pix_nil) {
					TPageEditor_ElementSelfOrAncestorBlock(self, table_parent_element_pix, &table_parent_inline_pix);
					if (table_parent_inline_pix != slim_pix_nil) {
						table_parent_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, table_parent_inline_pix);
						p_disp_style_ex->fOpaqueBGColor = table_parent_disp_style_ex->fOpaqueBGColor;
						TPageEditor_UnlocateInlineDisplayStyleEx(self, table_parent_inline_pix);
					}
				}
				TPageEditor_UnlocateItem(self, parent_element_pix);
			}
		} else {
			p_disp_style_ex->fOpaqueBGColor = bg_color;
		}
		text_decor = parent_inline->fDisplayStyle.fTextDecor;
		text_decor &= mask;
		if ((text_decor & SLIM_STYLE_TEXTDECOR_UNDERLINE) &&
			(!(inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_UNDERLINE))) {
			inline_item->fDisplayStyle.fUnderlineColor =
				line_color_specified ? line_color : parent_inline->fDisplayStyle.fUnderlineColor;
		}
		if ((text_decor & SLIM_STYLE_TEXTDECOR_OVERLINE) &&
			(!(inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_OVERLINE))) {
			p_disp_style_ex->fOverlineColor =
				line_color_specified ? line_color : parent_disp_style_ex->fOverlineColor;
		}
		if ((text_decor & SLIM_STYLE_TEXTDECOR_LINETHROUGH) &&
			(!(inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_LINETHROUGH))) {
			p_disp_style_ex->fLineThroughColor =
				line_color_specified ? line_color : parent_disp_style_ex->fLineThroughColor;
		}
		inline_item->fDisplayStyle.fTextDecor |= text_decor;
		TPageEditor_UnlocateInlineDisplayStyleEx(self, parent_inline_pix);
		TPageEditor_UnlocateItem(self, parent_inline_pix);
	} else {
		p_disp_style_ex->fOpaqueBGColor = SLIM_COLOR_WHITE;
	}
	
	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);
	TPageEditor_UpdateInlineDisplayStyleEx(self, &inline_item->fDisplayStyleEx, p_disp_style_ex);
	
	TPageEditor_UnlockItem(self, in_inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_ComputeMarkerInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_pix in_inline_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item, *parent;
	TPageFont *page_font;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TEditorStyle_InlineDisplayEx disp_style_ex, *p_disp_style_ex;
	slim_int flag, position, numer, denom, width, ascent, descent;
	slim_bool is_image;
	slim_pix parent_pix, marker_pix, page_image_pix, image_incl_pix, page_font_pix;
	TEditorItem *marker;
	TURLString image_url, incl_url;
	TPageImage *page_image;
	TPageInclusion_Image *image_incl;
	TPageDepot *depot;
	TElementStyleReader reader;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	ascent = SLIM_STYLE_ENUM_100;
	descent = SLIM_STYLE_ENUM_100;
#endif

	SLIM_INT_UNINITIALIZE(ascent);
	SLIM_INT_UNINITIALIZE(descent);

	depot = TPageEditor_PageDepot(self);
	parent_pix = TPageEditor_ParentItem(self, in_inline_pix); SLIM_ASSERT(parent_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	element = TPageEditor_LockItem(self, in_element_pix);
	inline_item = TPageEditor_LockItem(self, in_inline_pix);
	cur_style = &element->fCurrentStyle;
	marker_pix = inline_item->fParagraphItem;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);
	p_style_ex->fDirection = TElementStyleReader_Direction(&reader);
	/*
	 * Ugh!: We assume that it's impossible to specify CSS unicode-bidi property to
	 * Ugh!: a list marker itself. If it's possible, we have to use
	 * Ugh!: TElementStyleReader_UnicodeBidi to get the property.
	 */
	p_style_ex->fUnicodeBidi = SLIM_STYLE_ENUM_NORMAL;
	page_font_pix = TElementStyleReader_PageFont(&reader);
	
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
		PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
			&p_style_ex->fLineHeight, &numer, &denom);
	} else {
		TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
			&p_style_ex->fLineHeight, &numer, &denom);
	}
	if (p_style_ex->fLineHeight == -1) {
		if (page_font->fFontMetricsInfo.fHeight >= 0) {
			p_style_ex->fLineHeight = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
		} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
			p_style_ex->fLineHeight = slim_www_adjust_coord2(
				SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
				SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
		} else {
			p_style_ex->fLineHeight = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
		}
	}
	p_style_ex->fPageFont = page_font_pix;
	p_style_ex->fAWSFont = page_font->fAWSFont;
	TPageDepot_UnlocateItem(depot, page_font_pix);
	
	inline_item->fDisplayStyle.fColor = TElementStyleReader_Color(&reader);
	inline_item->fDisplayStyle.fTextDecor = TElementStyleReader_TextDecoration(&reader);
	inline_item->fDisplayStyle.fUnderlineColor = SLIM_COLOR_TRANSPARENT;

	if (marker_pix) {
		flag = SLIM_FLAG_NONE;
		page_image_pix = slim_pix_nil;

		marker = TPageEditor_LockItem(self, marker_pix);
		/* check list-style-type update */
		marker->uMarker.fSymbol = (slim_short)TElementStyleReader_ListStyleType(&reader);
		/* check list-style-position update */
		position = TElementStyleReader_ListStylePosition(&reader);
		if (position == SLIM_STYLE_ENUM_INSIDE)
			flag |= SLIM_EDITOR_MARKER_INSIDE;

		/* check list-style-image update */
		image_url = TElementStyleReader_ListStyleImage(&reader);
		page_image_pix = marker->uMarker.fPageImage;
		if (page_image_pix) {
			image_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
			image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
			incl_url = image_incl->fBase.fRequestURL;
			if (!image_url || !TURLString_EqualUS(incl_url, image_url)) {
				/* unbind pageimage */
				page_image = TPageDepot_LocateItem(depot, page_image_pix);
				page_image->fPageImageFlag |= SLIM_PAGEIMAGE_SWAPPED_OUT;
				page_image->fImageElement = slim_pix_nil;
				TPageDepot_UnlocateItem(depot, page_image_pix);
				marker->uMarker.fPageImage = slim_pix_nil;
				page_image_pix = slim_pix_nil;
				image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_OUT;	
				depot->fFlag |= SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
			}
			TPageDepot_UnlocateItem(depot, image_incl_pix);
		}
		if (image_url && !page_image_pix) {
			page_image_pix = TPageDepot_NewPageListItemImage(depot, image_url);
			if (page_image_pix) {
				image_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
				image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
				page_image = TPageDepot_LocateItem(depot, page_image_pix);
				image_incl->fFlag |= SLIM_IMAGEINC_DISPLAYPERMITTED;
				page_image->fImageElement = in_element_pix;
				TPageDepot_UnlocateItem(depot, image_incl_pix);
				TPageDepot_UnlocateItem(depot, page_image_pix);
				marker->uMarker.fPageImage = page_image_pix;
			}
		}

		is_image = TPageEditor_MarkerMetrics(self, marker->uMarker.fSymbol,
						marker->uMarker.fValue, p_style_ex->fAWSFont, p_style_ex->fDirection,
						page_image_pix, &width, &ascent, &descent);
		marker->uMarker.fRect.fWidth = width;
		marker->uMarker.fRect.fHeight = ascent + descent;

		if (marker->uMarker.fSymbol != SLIM_STYLE_ENUM_NONE || is_image)
			flag |= SLIM_EDITOR_MARKER_PADDING;
		if (is_image)
			flag |= SLIM_EDITOR_MARKER_IMAGEMETRICS;
		marker->uMarker.fMarkerFlag = (slim_short)flag;
		TPageEditor_UnlockItem(self, marker_pix);

		/* Ugh!: To handle exceptional treatment of vertical positioning of markers, the ascent of the marker is
		 * stored in an unused field of p_style_ex->fVerticalAlignPx.  I did not want to append the exceptional field
		 * to the marker struct... */
		page_font = TPageDepot_LocateItem(depot, page_font_pix);
		p_style_ex->fVerticalAlignPx = ascent; SLIM_ASSERT(p_style_ex->fVerticalAlignEnum != SLIM_STYLE_ENUM_ANON);
		if (ascent < page_font->fFontMetricsInfo.fAscent)
			ascent = page_font->fFontMetricsInfo.fAscent;
		if (descent < page_font->fFontMetricsInfo.fDescent)
			descent = page_font->fFontMetricsInfo.fDescent;
		TPageDepot_UnlocateItem(depot, page_font_pix);

	}
	if (p_style_ex->fLineHeight < ascent + descent)
		p_style_ex->fLineHeight = ascent + descent;
	p_style_ex->fAscent = ascent;
	p_style_ex->fDescent = descent;
	p_style_ex->fV = -p_style_ex->fAscent -
		(p_style_ex->fLineHeight - (p_style_ex->fAscent + p_style_ex->fDescent)) / 2;
	p_style_ex->fTextTransform = SLIM_STYLE_ENUM_NONE;
	TPageEditor_CalcInlineVPosition(self, in_inline_pix, parent_pix, p_style_ex);
	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	/* display style ex */
	p_disp_style_ex = TPageEditor_CopyInlineDisplayStyleEx(self, inline_item->fDisplayStyleEx, &disp_style_ex);
	p_disp_style_ex->fBackgroundAttachment = SLIM_STYLE_ENUM_SCROLL;
	p_disp_style_ex->fBackgroundColor = SLIM_COLOR_TRANSPARENT;
	p_disp_style_ex->fBackgroundImage = slim_pix_nil;
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] = 0;
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] = 0;
	p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X] = SLIM_STYLE_UNIT_PX;
	p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y] = SLIM_STYLE_UNIT_PX;
	p_disp_style_ex->fBackgroundRepeat = SLIM_STYLE_ENUM_REPEAT;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_TOP] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_RIGHT] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_BOTTOM] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderColor[SLIM_STYLE_LEFT] = SLIM_COLOR_BLACK;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_NONE;
	p_disp_style_ex->fOverlineColor = SLIM_COLOR_TRANSPARENT;
	p_disp_style_ex->fLineThroughColor = SLIM_COLOR_TRANSPARENT;
	
	parent = TPageEditor_LocateItem(self, parent_pix);
	inline_item->fDisplayStyle.fTextDecor |= parent->fDisplayStyle.fTextDecor;
	TPageEditor_UnlocateItem(self, parent_pix);
	
	p_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);

	TPageEditor_UpdateInlineDisplayStyleEx(self, &inline_item->fDisplayStyleEx, p_disp_style_ex);

	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, in_inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute0InlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix inline_pix, parent_pix, page_font_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item, *parent;
	TPageFont *page_font;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TEditorStyle_InlineDisplayEx disp_style_ex, *p_disp_style_ex, *parent_display_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_int numer, denom, unit, err, e;
	TPageDepot *depot;
	TElementStyleReader reader;
	TColor line_color;
	slim_bool line_color_specified;

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	parent_pix = TPageEditor_ParentItem(self, inline_pix); SLIM_ASSERT(parent_pix);

	depot = TPageEditor_PageDepot(self);
	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	parent = TPageEditor_LockItem(self, parent_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);
	page_font_pix = TElementStyleReader_PageFont(&reader);
	
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
		PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
			&p_style_ex->fLineHeight, &numer, &denom);
	} else {
		TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
			&p_style_ex->fLineHeight, &numer, &denom);
	}
	if (p_style_ex->fLineHeight == -1) {
		if (page_font->fFontMetricsInfo.fHeight >= 0) {
			p_style_ex->fLineHeight = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
		} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
			p_style_ex->fLineHeight = slim_www_adjust_coord2(
				SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
				SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
		} else {
			p_style_ex->fLineHeight = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
		}
	}
	p_style_ex->fPageFont = page_font_pix;
	p_style_ex->fAWSFont = page_font->fAWSFont;
	p_style_ex->fAscent = page_font->fFontMetricsInfo.fAscent;
	p_style_ex->fDescent = page_font->fFontMetricsInfo.fDescent;
	TPageDepot_UnlocateItem(depot, page_font_pix);
	
	inline_item->fDisplayStyle.fColor = TElementStyleReader_Color(&reader);
	inline_item->fDisplayStyle.fTextDecor = TElementStyleReader_TextDecoration(&reader);
	line_color_specified = TElementStyleReader_LineColor(&reader, &line_color);
	if (inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_UNDERLINE)
		inline_item->fDisplayStyle.fUnderlineColor = inline_item->fDisplayStyle.fColor;
	else if (!(parent->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_UNDERLINE))
		inline_item->fDisplayStyle.fUnderlineColor = SLIM_COLOR_TRANSPARENT;
	else if (line_color_specified)
		inline_item->fDisplayStyle.fUnderlineColor = line_color;
	else
		inline_item->fDisplayStyle.fUnderlineColor = parent->fDisplayStyle.fUnderlineColor;
	/* inline_item->fV = 0; // fV should be preserved when called from TPageEditor_ComputeElementStyle()... */

	TElementStyleReader_VerticalAlign(&reader, &p_style_ex->fVerticalAlignEnum, &p_style_ex->fVerticalAlignPx,
			&unit);
	if (p_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_ANON && unit == SLIM_STYLE_UNIT_PERCENT) {
		p_style_ex->fVerticalAlignPx = slim_www_adjust_coord2(p_style_ex->fLineHeight,
			p_style_ex->fVerticalAlignPx, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TElementStyleReader_BorderWidth(&reader, p_style_ex->fBorderWidth, TBrowserPane_Mag(self->fPane));
	p_style_ex->fWhiteSpace = TElementStyleReader_WhiteSpace(&reader);
	p_style_ex->fLetterSpacing = TElementStyleReader_LetterSpacing(&reader);
	p_style_ex->fWordSpacing = TElementStyleReader_WordSpacing(&reader);
	p_style_ex->fDirection = TElementStyleReader_Direction(&reader);
	p_style_ex->fUnicodeBidi = TElementStyleReader_UnicodeBidi(&reader);
	p_style_ex->fTextTransform = TElementStyleReader_TextTransform(&reader);

	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	/* display style ex */
	p_disp_style_ex = TPageEditor_CopyInlineDisplayStyleEx(self, inline_item->fDisplayStyleEx, &disp_style_ex);

	parent_display_ex = TPageEditor_LockInlineDisplayStyleEx(self, parent_pix);
	p_disp_style_ex->fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);
	err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, &reader,
		&p_disp_style_ex->fBackgroundImage, &p_disp_style_ex->fBackgroundAttachment);
	if (err == SLIM_E_NOMEM)
		goto error_exit;
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_X,
										 &p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X]);
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_Y,
										 &p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y]);
	p_disp_style_ex->fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(&reader);
	if (p_disp_style_ex->fBackgroundColor == SLIM_COLOR_TRANSPARENT)
		p_disp_style_ex->fOpaqueBGColor = parent_display_ex->fOpaqueBGColor;
	else
		p_disp_style_ex->fOpaqueBGColor = p_disp_style_ex->fBackgroundColor;
	TElementStyleReader_BorderColor(&reader, p_disp_style_ex->fBorderColor);
	TElementStyleReader_BorderStyle(&reader, p_disp_style_ex->fBorderStyle);
	p_disp_style_ex->fOutlineStyle = TElementStyleReader_OutlineStyle(&reader);
	if (p_disp_style_ex->fOutlineStyle == SLIM_STYLE_ENUM_NONE)
		p_disp_style_ex->fOutlineWidth = 0;
	else
		p_disp_style_ex->fOutlineWidth = TElementStyleReader_OutlineWidth(&reader, TBrowserPane_Mag(self->fPane));
	p_disp_style_ex->fOutlineOffset = TElementStyleReader_OutlineOffset(&reader);
	TElementStyleReader_OutlineColor(&reader, &e, &p_disp_style_ex->fOutlineColor);
	if (inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_OVERLINE)
		p_disp_style_ex->fOverlineColor = inline_item->fDisplayStyle.fColor;
	else if (!(parent->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_OVERLINE))
		p_disp_style_ex->fOverlineColor = SLIM_COLOR_TRANSPARENT;
	else if (line_color_specified)
		p_disp_style_ex->fOverlineColor = line_color;
	else
		p_disp_style_ex->fOverlineColor = parent_display_ex->fOverlineColor;
	if (inline_item->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_LINETHROUGH)
		p_disp_style_ex->fLineThroughColor = inline_item->fDisplayStyle.fColor;
	else if (!(parent->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_LINETHROUGH))
		p_disp_style_ex->fLineThroughColor = SLIM_COLOR_TRANSPARENT;
	else if (line_color_specified)
		p_disp_style_ex->fLineThroughColor = line_color;
	else
		p_disp_style_ex->fLineThroughColor = parent_display_ex->fLineThroughColor;
	inline_item->fDisplayStyle.fTextDecor |= parent->fDisplayStyle.fTextDecor;
	p_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	TPageEditor_UnlockInlineDisplayStyleEx(self, parent_pix);

	TPageEditor_UpdateInlineDisplayStyleEx(self, &inline_item->fDisplayStyleEx, p_disp_style_ex);

	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, parent_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
	
error_exit:
	TPageEditor_UnlocateInlineDisplayStyleEx(self, parent_pix);
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, parent_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_false;
}

slim_bool
TPageEditor_Compute1InlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix inline_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	cur_style = &element->fCurrentStyle;

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	PageEditor_ComputeMargin0(&reader, p_style_ex->fMargin);
	PageEditor_ComputePadding0(&reader, p_style_ex->fPadding);
	TElementStyleReader_Unlocate(&reader);
	if (TBrowserPane_RestrictHSpace(self->fPane)) {
		if (p_style_ex->fMargin[SLIM_STYLE_LEFT] < 0)
			p_style_ex->fMargin[SLIM_STYLE_LEFT] = 0;
		if (p_style_ex->fMargin[SLIM_STYLE_RIGHT] < 0)
			p_style_ex->fMargin[SLIM_STYLE_RIGHT] = 0;
	}
	if (TBrowserPane_RestrictVSpace(self->fPane)) {
		p_style_ex->fPadding[SLIM_STYLE_TOP] = 0;
		p_style_ex->fPadding[SLIM_STYLE_BOTTOM] = 0;
	}

	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute2InlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix inline_pix, block_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Block *block;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;
	slim_int width100, height100;

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	TPageEditor_ContainingBlockSize(self, in_element_pix, &width100, &height100, slim_nil);

	style_class = TPageEditor_ElementStyleClass(self);
	element = TPageEditor_LockItem(self, in_element_pix);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	block_pix = TPageEditor_AncestorBlock(self, inline_item->fParagraphItem);
	block = TPageEditor_LockItem(self, block_pix);
	cur_style = &element->fCurrentStyle;

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	PageEditor_ComputeMargin(&reader, p_style_ex->fMargin, block->fStyle.fWidth);
	PageEditor_ComputePadding(&reader, p_style_ex->fPadding, block->fStyle.fWidth);
	TPageEditor_ComputeInlineRelOffset(self, &reader, inline_item, p_style_ex, width100, height100);
	TElementStyleReader_Unlocate(&reader);
	if (TBrowserPane_RestrictHSpace(self->fPane)) {
		if (p_style_ex->fMargin[SLIM_STYLE_LEFT] < 0)
			p_style_ex->fMargin[SLIM_STYLE_LEFT] = 0;
		if (p_style_ex->fMargin[SLIM_STYLE_RIGHT] < 0)
			p_style_ex->fMargin[SLIM_STYLE_RIGHT] = 0;
	}
	if (TBrowserPane_RestrictVSpace(self->fPane)) {
		p_style_ex->fPadding[SLIM_STYLE_TOP] = 0;
		p_style_ex->fPadding[SLIM_STYLE_BOTTOM] = 0;
	}

	TPageEditor_CalcInlineVPosition(self, inline_pix, TPageEditor_ParentItem(self, inline_pix), p_style_ex);
	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

static void
TPageEditor_ComputeReplacedStyleX(TPageEditor *self, TElementStyleReader *in_reader,
								  slim_int in_width_100, slim_pix in_para_pix,
								  slim_int in_bind_type, slim_int in_type,
								  slim_int *inout_width, slim_int *inout_height,
								  TEditorStyle_InlineEx *inout_style_ex)
{
	slim_int w, new_width, w_width100;
	slim_pix box_pix;
	TEditorItem_Block *block;

	if (in_width_100 < 0)
		w = 0;	/* Ugh!: use view port or table cell width? */
	else
		w = in_width_100;
	TPageEditor_ComputeReplacedMarginPadding(self, in_reader,
		inout_style_ex, w, *inout_width, in_bind_type, in_para_pix);

	if (!TBrowserPane_IsFitIntoPane(self->fPane))
		return;

	if (inout_style_ex->fMargin[SLIM_STYLE_LEFT] < 0)
		inout_style_ex->fMargin[SLIM_STYLE_LEFT] = 0;
	if (inout_style_ex->fMargin[SLIM_STYLE_RIGHT] < 0)
		inout_style_ex->fMargin[SLIM_STYLE_RIGHT] = 0;
	w = inout_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + inout_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
		inout_style_ex->fMargin[SLIM_STYLE_LEFT] + inout_style_ex->fMargin[SLIM_STYLE_RIGHT] +
		inout_style_ex->fPadding[SLIM_STYLE_LEFT] + inout_style_ex->fPadding[SLIM_STYLE_RIGHT];
	/* margin is weaker than padding strategy */
	w_width100 = in_width_100;
	if (in_width_100 <= 0)	/* Ugh!: "in_width_100 < 0" */ {
		box_pix = TPageEditor_FindAncestor(self, in_para_pix, SLIM_EDITOR_TYPEID_TCELL);
		if (box_pix) {
			box_pix = TPageEditor_FirstChild(self, box_pix);
			box_pix = TPageEditor_FirstChild(self, box_pix);
			block = TPageEditor_LocateItem(self, box_pix);
			w_width100 = block->fRect.fWidth;
			TPageEditor_UnlocateItem(self, box_pix);
		} else {
			w_width100 = TPageLayout_RootBlockWidth(self->fPageLayout);
		}
	}
	if (*inout_width + w > w_width100) {
		new_width = w_width100;
		if (w > 0) {
			new_width = TPageEditor_AdjustBorderMarginPadding(self,
				w_width100, slim_false, *inout_width, SLIM_INT_MAX,
				inout_style_ex->fBorderWidth, inout_style_ex->fPadding, inout_style_ex->fMargin);
		}
		SLIM_ASSERT(*inout_width > 0);
		if(in_type == SLIM_EDITOR_TYPEID_EMBED && new_width != *inout_width)
			*inout_height = slim_www_adjust_coord2(*inout_height, new_width, *inout_width);
		*inout_width = new_width;
	}
}

static slim_int
TPageEditor_CalcAvailWidthForReplacedInline(TPageEditor *self, slim_pix in_block_pix, slim_pix in_item_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	TEditorItem *item;
	slim_pix para_pix;
	slim_int para_ty, para_by, line_y, item_y, r_edge, l_edge;

	item = TPageEditor_LocateItem(self, in_item_pix);
	switch(item->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_IFRAME:
		item_y = item->uReplaced.fRect.fY;
		break;
	default:
		SLIM_ASSERT(slim_false);
		item_y = 0;
		break;
	}
	TPageEditor_UnlocateItem(self, in_item_pix);

	para_pix = TPageEditor_ParentItem(self, in_item_pix);
	item = TPageEditor_LocateItem(self, para_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH);
	para_ty = item->uParagraph.fRect.fY;
	para_by = para_ty + item->uParagraph.fRect.fHeight;
	TPageEditor_UnlocateItem(self, para_pix);

	if(item_y == SLIM_INT_MIN){
		/* uReplaced.fRect.fY must not be set yet */
		line_y = para_by;
	}else if(item_y >= 0){
		line_y = item_y + para_ty;
	}else{
		SLIM_ASSERT(slim_false);
		line_y = para_ty;
	}

	if (TBrowserPane_SlashingFloat(self->fPane)) {
		block = TPageEditor_LocateItem(self, in_block_pix);
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_block_pix);
		l_edge = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT];
		r_edge = block->fRect.fWidth - style_ex->fPadding[SLIM_STYLE_RIGHT] - style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
		if (r_edge < l_edge)
			r_edge = l_edge;
		TPageEditor_UnlocateBlockStyleEx(self, in_block_pix);
		TPageEditor_UnlocateItem(self, in_block_pix);
	} else {
		TPageEditor_CalcAvailWidth(self, in_block_pix, line_y, &l_edge, &r_edge);
	}

	return (r_edge - l_edge);
}

static slim_int
TPageEditor_CalcReplacedWidthPercentBase(TPageEditor *self, slim_pix in_pix, slim_int in_parent_width)
{
	TEditorItem *item;
	slim_bool br;

#if 0
	if (!TPageEditor_HTMLQuirksMode(self))
		return in_parent_width;
#endif
	br = slim_false;
	while (in_pix){
		item = TPageEditor_LocateItem(self, in_pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_ROOT){
				br = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			item->uFloatBase.fFlag |= SLIM_EDITOR_FLOATBASE_NEEDREFORMAT;
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, in_pix);
		if (br)
			break;
		in_pix = TPageEditor_ParentItem(self, in_pix);
	}
	return TPageLayout_RootBlockWidth(TPageEditor_PageLayout(self));
}

static slim_int
TPageEditor_CalcReplacedHeightPercentBase(TPageEditor *self, slim_pix in_pix, slim_int in_parent_height)
{
	slim_int height;
	TEditorItem *item;
	TEditorItem_TCell *tcell;
	TEditorStyle_BlockEx *style_ex;
	slim_pix pix, fb_pix, tcell_pix;
	slim_int docbase_mbp, last_hscrollbar_height;
	slim_bool br, found_docbase;

	/* Ugh!: merge with TPageEditor_CalcHeightPercentBase() */

	height = -1;

	item = TPageEditor_LocateItem(self, in_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK
		&& item->uBlock.fBlockType == SLIM_EDITOR_BOX_TCELL) {
		fb_pix = TPageEditor_ParentItem(self, in_pix);
		{
			TEditorItem_FloatBase *fb;
			fb = TPageEditor_LocateItem(self, fb_pix);
			fb->fFlag |= SLIM_EDITOR_FLOATBASE_NEEDREFORMAT;
			TPageEditor_UnlocateItem(self, fb_pix);
		}
		tcell_pix = TPageEditor_ParentItem(self, fb_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcell_pix) == SLIM_EDITOR_TYPEID_TCELL);
		tcell = TPageEditor_LocateItem(self, tcell_pix);
		if ((tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_HEIGHT_PX) != 0)
			height = tcell->fStyle.fHeight;
		TPageEditor_UnlocateItem(self, tcell_pix);
	}
	TPageEditor_UnlocateItem(self, in_pix);
	if (height >= 0)
		return height;
	if (!TPageEditor_HTMLQuirksMode(self))
		return in_parent_height;

	br = found_docbase = slim_false;
	pix = in_pix;
	docbase_mbp = last_hscrollbar_height = 0;
	while (pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_SCELL ||
				item->uBlock.fBlockType == SLIM_EDITOR_BOX_MCELL)
				break;
			if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_DOCBASE) {
				found_docbase = slim_true;
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				docbase_mbp += item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP] + item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM]
					+ style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
					+ style_ex->fPadding[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_BOTTOM];
				if ((item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
					docbase_mbp += last_hscrollbar_height;
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
			}
			if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_ROOT) {
				height = TPageLayout_RootBlockHeight(TPageEditor_PageLayout(self)) - docbase_mbp;
				/* Ugh!: if scroll is auto, add scroll bar width */
				if (height < 0)
					height = 0;
				br = slim_true;
			} else if (!(item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH)) {
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				if (style_ex->fHeight >= 0 || style_ex->fOriginHeight >= 0) {
					if (style_ex->fHeight >= 0) {
						height = item->uBlock.fRect.fHeight
								- style_ex->fBorderWidth[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
								- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fPadding[SLIM_STYLE_BOTTOM];
					} else {
						height = style_ex->fOriginHeight;
						if (height > style_ex->fMaxHeight)
							height = style_ex->fMaxHeight;
						if (height < style_ex->fMinHeight)
							height = style_ex->fMinHeight;
					}
					if ((item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
						height -= last_hscrollbar_height;
					}
					if (height < 0)
						height = 0;
					br = slim_true;
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			item->uFloatBase.fFlag |= SLIM_EDITOR_FLOATBASE_NEEDREFORMAT;
			if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase) ||
				SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase) ||
				SLIM_EDITOR_FLOATBASE_ISTABLECELL(&item->uFloatBase) ||
				SLIM_EDITOR_FLOATBASE_ISTABLECAPTION(&item->uFloatBase)) {
				br = slim_true;
			} else if (!found_docbase &&
				!SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase) &&
				!SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase)) {
				br = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_SCROLL:
		case SLIM_EDITOR_TYPEID_MARQUEE:
			if (item->uScroll.fScrollFlag & SLIM_EDITOR_SCROLL_HSCROLLBAR) {
				last_hscrollbar_height = TPageEditor_OverflowHScrollBarHeight(self);
			} else {
				last_hscrollbar_height = 0;
			}
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (br)
			break;
		pix = TPageEditor_ParentItem(self, pix);
	}
	return height;
}

static void
PageEditor_ApplyImageMag(slim_int *inout_value, slim_int in_unit, slim_int in_numer, slim_int in_denom)
{
	if (*inout_value > 0 && in_unit != SLIM_STYLE_UNIT_PERCENT) {
		*inout_value = slim_www_adjust_coord2(*inout_value, in_numer, in_denom);
		if (*inout_value == 0)
			*inout_value = 1;
	}
}

void
TPageEditor_PreAdjustImageSizeX(TPageEditor *self, TEditorReplacedInfo *inout_info)
{
	slim_int numer, denom;

	/* image mag */
	numer = TBrowserPane_ImageMagNumer(self->fPane);
	denom = TBrowserPane_ImageMagDenom(self->fPane);
	if (numer != denom) {
		PageEditor_ApplyImageMag(&inout_info->fWidth.fValue, inout_info->fWidth.fUnit, numer, denom);
		PageEditor_ApplyImageMag(&inout_info->fMinWidth.fValue, inout_info->fMinWidth.fUnit, numer, denom);
		if (inout_info->fMaxWidth.fValue != SLIM_INT_MAX) {
			PageEditor_ApplyImageMag(&inout_info->fMaxWidth.fValue, inout_info->fMaxWidth.fUnit, numer, denom);
		}
		PageEditor_ApplyImageMag(&inout_info->fIntrinsicWidth, SLIM_STYLE_UNIT_PX, numer, denom);
		PageEditor_ApplyImageMag(&inout_info->fHeight.fValue, inout_info->fHeight.fUnit, numer, denom);
		PageEditor_ApplyImageMag(&inout_info->fMinHeight.fValue, inout_info->fMinHeight.fUnit, numer, denom);
		if (inout_info->fMaxHeight.fValue != SLIM_INT_MAX) {
			PageEditor_ApplyImageMag(&inout_info->fMaxHeight.fValue, inout_info->fMaxHeight.fUnit, numer, denom);
		}
		PageEditor_ApplyImageMag(&inout_info->fIntrinsicHeight, SLIM_STYLE_UNIT_PX, numer, denom);
	}
}

void
TPageEditor_PostAdjustImageSizeX(TPageEditor *self, TEditorReplacedInfo *inout_info)
{
	TPageDepot *depot;
	slim_int width, height, max;

	width = inout_info->fWidth.fValue;
	height = inout_info->fHeight.fValue;

	if (width == -1 || height == -1)
		return;
	SLIM_ASSERT(inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PX && inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PX);

	depot = TPageEditor_PageDepot(self);

	/* image size limit */
	if (depot->fClass->fMaxImageWidth != 0) {
		if (depot->fClass->fMaxImageWidth < 0) {
			max = TPageLayout_ViewPortWidth(&self->fPane->fPageLayout);
		} else {
			max = depot->fClass->fMaxImageWidth;
		}
		if (max < 0)
			max = 0;
		if (width > max) {
			height = slim_www_adjust_coord2(max, height, width);
			width = max;
		}
	}
	if (depot->fClass->fMaxImageHeight != 0) {
		if (depot->fClass->fMaxImageHeight < 0) {
			max = TPageLayout_ViewPortHeight(&self->fPane->fPageLayout);
		} else {
			max = depot->fClass->fMaxImageHeight;
		}
		if (max < 0)
			max = 0;
		if (height > max) {
			width = slim_www_adjust_coord2(max, width, height);
			height = max;
		}
	}
	inout_info->fWidth.fValue = width;
	inout_info->fHeight.fValue = height;
}

void
TPageEditor_PreAdjustImageSize(TPageEditor *self, TEditorReplacedInfo *inout_info)
{
	if (self->fClass->fPreAdjustImageSize)
		(*self->fClass->fPreAdjustImageSize)(self, inout_info);
	else
		TPageEditor_PreAdjustImageSizeX(self, inout_info);
}

void
TPageEditor_PostAdjustImageSize(TPageEditor *self, TEditorReplacedInfo *inout_info)
{
	if (self->fClass->fPostAdjustImageSize)
		(*self->fClass->fPostAdjustImageSize)(self, inout_info);
	else
		TPageEditor_PostAdjustImageSizeX(self, inout_info);
}

/* This function is used by TPageEditor_Compute1ReplacedInlineStyle() and TPageEditor_Compute1ImageInlineStyle() */
static void
TPageEditor_Prepare1ReplacedInlineSize(TPageEditor *self, TElementStyleReader *in_reader,
									   slim_int in_type, TEditorReplacedInfo *inout_info)
{
	slim_int width0 = inout_info->fIntrinsicWidth, height0 = inout_info->fIntrinsicHeight;

	inout_info->fWidth.fValue = TElementStyleReader_Width(in_reader, &inout_info->fWidth.fUnit);
	inout_info->fHeight.fValue = TElementStyleReader_Height(in_reader, &inout_info->fHeight.fUnit);
	inout_info->fMinWidth.fValue = TElementStyleReader_MinWidth(in_reader, &inout_info->fMinWidth.fUnit);
	inout_info->fMinHeight.fValue = TElementStyleReader_MinHeight(in_reader, &inout_info->fMinHeight.fUnit);
	inout_info->fMaxWidth.fValue = TElementStyleReader_MaxWidth(in_reader, &inout_info->fMaxWidth.fUnit);
	inout_info->fMaxHeight.fValue = TElementStyleReader_MaxHeight(in_reader, &inout_info->fMaxHeight.fUnit);
	/* note: change 0% to 0px to simplify the caliculation */
	if (inout_info->fWidth.fValue == 0)
		inout_info->fWidth.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fHeight.fValue == 0)
		inout_info->fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMinWidth.fValue == 0)
		inout_info->fMinWidth.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMinHeight.fValue == 0)
		inout_info->fMinHeight.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMaxWidth.fValue == 0)
		inout_info->fMaxWidth.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMaxHeight.fValue == 0)
		inout_info->fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	/* adjust image size */
	if (in_type == SLIM_EDITOR_TYPEID_IMAGE) {
		TPageEditor_PreAdjustImageSize(self, inout_info);
		if (!inout_info->fKeepAspect) {
			inout_info->fIntrinsicWidth = width0;
			inout_info->fIntrinsicHeight = height0;
		}
	}

	/* check 0 is specified explicitly ("10px * 1% => 0px" is not explicit) */
	inout_info->fSpecifiedWidthIsZero = (inout_info->fMinWidth.fValue == 0 && (inout_info->fWidth.fValue == 0 || inout_info->fMaxWidth.fValue == 0));
	inout_info->fSpecifiedHeightIsZero = (inout_info->fMinHeight.fValue == 0 && (inout_info->fHeight.fValue == 0 || inout_info->fMaxHeight.fValue == 0));

	/* width, min-width, max-width */
	if (inout_info->fWidth.fValue == -1) {
		inout_info->fWidth.fUnit = SLIM_STYLE_UNIT_PX;
	} else if (inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fWidth.fValue = width0;
		inout_info->fWidth.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMinWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fMinWidth.fValue = 0;
		inout_info->fMinWidth.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMaxWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fMaxWidth.fValue = SLIM_INT_MAX;
		inout_info->fMaxWidth.fUnit = SLIM_STYLE_UNIT_PX;
	}
	SLIM_ASSERT(inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMinWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMaxWidth.fUnit == SLIM_STYLE_UNIT_PX);
	if (in_type == SLIM_EDITOR_TYPEID_INPUT) {
		TPageEditor_AdjustBlockWidthPolicy(self, &inout_info->fWidth.fValue, &inout_info->fMinWidth.fValue, &inout_info->fMaxWidth.fValue);
	}
	if (inout_info->fMinWidth.fValue > inout_info->fMaxWidth.fValue)
		inout_info->fMaxWidth.fValue = inout_info->fMinWidth.fValue;

	/* height, min-height, max-height */
	if (inout_info->fHeight.fValue == -1) {
		inout_info->fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	} else if (inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fHeight.fValue = height0;
		inout_info->fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMinHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fMinHeight.fValue = 0;
		inout_info->fMinHeight.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMaxHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fMaxHeight.fValue = SLIM_INT_MAX;
		inout_info->fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	}
	SLIM_ASSERT(inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMinHeight.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMaxHeight.fUnit == SLIM_STYLE_UNIT_PX);
	if (in_type == SLIM_EDITOR_TYPEID_INPUT) {
		TPageEditor_AdjustBlockHeightPolicy(self, slim_nil, &inout_info->fHeight.fValue, &inout_info->fMinHeight.fValue, &inout_info->fMaxHeight.fValue);
	}
	if (inout_info->fMinHeight.fValue > inout_info->fMaxHeight.fValue)
		inout_info->fMaxHeight.fValue = inout_info->fMinHeight.fValue;
}

/* This function is used by TPageEditor_Compute2ReplacedInlineStyle() and TPageEditor_Compute2ImageInlineStyle() */
static void
TPageEditor_Prepare2ReplacedInlineSize(TPageEditor *self, TElementStyleReader *in_reader, slim_pix in_cont_pix,
									   slim_int in_type, TEditorReplacedInfo *inout_info)
{
	slim_int width100 = inout_info->fContainingWidth, height100 = inout_info->fContainingHeight;

	/* W A R N I N G: width100, height100 can be -1 (auto-size) */

	inout_info->fWidth.fValue = TElementStyleReader_Width(in_reader, &inout_info->fWidth.fUnit);
	inout_info->fHeight.fValue = TElementStyleReader_Height(in_reader, &inout_info->fHeight.fUnit);
	inout_info->fMinWidth.fValue = TElementStyleReader_MinWidth(in_reader, &inout_info->fMinWidth.fUnit);
	inout_info->fMinHeight.fValue = TElementStyleReader_MinHeight(in_reader, &inout_info->fMinHeight.fUnit);
	inout_info->fMaxWidth.fValue = TElementStyleReader_MaxWidth(in_reader, &inout_info->fMaxWidth.fUnit);
	inout_info->fMaxHeight.fValue = TElementStyleReader_MaxHeight(in_reader, &inout_info->fMaxHeight.fUnit);
	/* note: change 0% to 0px to simplify the caliculation */
	if (inout_info->fWidth.fValue == 0)
		inout_info->fWidth.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fHeight.fValue == 0)
		inout_info->fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMinWidth.fValue == 0)
		inout_info->fMinWidth.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMinHeight.fValue == 0)
		inout_info->fMinHeight.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMaxWidth.fValue == 0)
		inout_info->fMaxWidth.fUnit = SLIM_STYLE_UNIT_PX;
	if (inout_info->fMaxHeight.fValue == 0)
		inout_info->fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	/* adjust image size */
	if (in_type == SLIM_EDITOR_TYPEID_IMAGE) {
		slim_int width0 = inout_info->fIntrinsicWidth, height0 = inout_info->fIntrinsicHeight;
		TPageEditor_PreAdjustImageSize(self, inout_info);
		if (!inout_info->fKeepAspect) {
			inout_info->fIntrinsicWidth = width0;
			inout_info->fIntrinsicHeight = height0;
		}
	}

	/* check 0 is specified explicitly ("10px * 1% => 0px" is not explicit) */
	inout_info->fSpecifiedWidthIsZero = (inout_info->fMinWidth.fValue == 0 && (inout_info->fWidth.fValue == 0 || inout_info->fMaxWidth.fValue == 0));
	inout_info->fSpecifiedHeightIsZero = (inout_info->fMinHeight.fValue == 0 && (inout_info->fHeight.fValue == 0 || inout_info->fMaxHeight.fValue == 0));

	if (inout_info->fWidth.fValue != -1 && inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		if (width100 < 0) {
			width100 = TPageEditor_CalcReplacedWidthPercentBase(self, in_cont_pix, width100);
			if (width100 < 0)
				inout_info->fWidth.fValue = -1;	/* in theory, this does not happen, but existing browsers handle the case... */
		}
	} else if ((inout_info->fMinWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) ||
			   (inout_info->fMaxWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) ||
			   in_type == SLIM_EDITOR_TYPEID_IFRAME /* for pseudo frame */) {
		if (width100 < 0) {
			width100 = TPageEditor_CalcReplacedWidthPercentBase(self, in_cont_pix, width100);
		}
	}
	if (inout_info->fHeight.fValue != -1 && inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		if (height100 < 0) {
			height100 = TPageEditor_CalcReplacedHeightPercentBase(self, in_cont_pix, height100);
			if (height100 < 0)
				inout_info->fHeight.fValue = -1;	/* see CSS2 Spec 10.5 (<percentage> of height) */
		}
	} else if ((inout_info->fMinHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) ||
			   (inout_info->fMaxHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) ||
			   in_type == SLIM_EDITOR_TYPEID_IFRAME /* for pseudo frame */) {
		if (height100 < 0) {
			height100 = TPageEditor_CalcReplacedHeightPercentBase(self, in_cont_pix, height100);
		}
	}

	/* width, min-width, max-width */
	if (inout_info->fWidth.fValue == -1) {
		inout_info->fWidth.fUnit = SLIM_STYLE_UNIT_PX;
	} else if (inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fWidth.fValue = slim_www_adjust_coord2(inout_info->fWidth.fValue,
			width100, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		inout_info->fWidth.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMinWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fMinWidth.fValue = slim_www_adjust_coord2(inout_info->fMinWidth.fValue,
			width100, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		inout_info->fMinWidth.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMaxWidth.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		inout_info->fMaxWidth.fValue = slim_www_adjust_coord2(inout_info->fMaxWidth.fValue,
			width100, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		inout_info->fMaxWidth.fUnit = SLIM_STYLE_UNIT_PX;
	}
	SLIM_ASSERT(inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMinWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMaxWidth.fUnit == SLIM_STYLE_UNIT_PX);
	if (in_type == SLIM_EDITOR_TYPEID_INPUT) {
		TPageEditor_AdjustBlockWidthPolicy(self, &inout_info->fWidth.fValue, &inout_info->fMinWidth.fValue, &inout_info->fMaxWidth.fValue);
	}
	if (inout_info->fMinWidth.fValue > inout_info->fMaxWidth.fValue)
		inout_info->fMaxWidth.fValue = inout_info->fMinWidth.fValue;

	/* height, min-height, max-height */
	if (inout_info->fHeight.fValue == -1) {
		inout_info->fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	} else if (inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		if (height100 < 0) {
			inout_info->fHeight.fValue = -1;
		} else {
			inout_info->fHeight.fValue = slim_www_adjust_coord2(inout_info->fHeight.fValue,
				height100, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		}
		inout_info->fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMinHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		if (height100 < 0) {
			inout_info->fMinHeight.fValue = 0;
		} else {
			inout_info->fMinHeight.fValue = slim_www_adjust_coord2(inout_info->fMinHeight.fValue,
				height100, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		}
		inout_info->fMinHeight.fUnit = SLIM_STYLE_UNIT_PX;
	}
	if (inout_info->fMaxHeight.fUnit == SLIM_STYLE_UNIT_PERCENT) {
		if (height100 < 0) {
			inout_info->fMaxHeight.fValue = SLIM_INT_MAX;
		} else {
			inout_info->fMaxHeight.fValue = slim_www_adjust_coord2(inout_info->fMaxHeight.fValue,
				height100, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		}
		inout_info->fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	}
	SLIM_ASSERT(inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMinHeight.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMaxHeight.fUnit == SLIM_STYLE_UNIT_PX);
	if (in_type == SLIM_EDITOR_TYPEID_INPUT) {
		TPageEditor_AdjustBlockHeightPolicy(self, slim_nil, &inout_info->fHeight.fValue, &inout_info->fMinHeight.fValue, &inout_info->fMaxHeight.fValue);
	}
	if (inout_info->fMinHeight.fValue > inout_info->fMaxHeight.fValue)
		inout_info->fMaxHeight.fValue = inout_info->fMinHeight.fValue;

	inout_info->fContainingWidth = width100;
	inout_info->fContainingHeight = height100;
}

static void
TPageEditor_ResolveReplacedInlineSizeConstraint(TPageEditor *self, TEditorReplacedInfo *inout_info)
{
	slim_int width = inout_info->fWidth.fValue;
	slim_int height = inout_info->fHeight.fValue;
	slim_int adjust_len;
	slim_bool auto_width = slim_false, auto_height = slim_false;

	SLIM_ASSERT(inout_info->fWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMinWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMaxWidth.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fHeight.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMinHeight.fUnit == SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT(inout_info->fMaxHeight.fUnit == SLIM_STYLE_UNIT_PX);

	if (width == -1) {
		width = inout_info->fIntrinsicWidth;
		auto_width = slim_true;
	}
	if (height == -1) {
		height = inout_info->fIntrinsicHeight;
		auto_height = slim_true;
	}

	if (!inout_info->fKeepAspect || (!auto_width && !auto_height)) {
		if (width > inout_info->fMaxWidth.fValue)
			width = inout_info->fMaxWidth.fValue;
		if (width < inout_info->fMinWidth.fValue)
			width = inout_info->fMinWidth.fValue;
		if (height > inout_info->fMaxHeight.fValue)
			height = inout_info->fMaxHeight.fValue;
		if (height < inout_info->fMinHeight.fValue)
			height = inout_info->fMinHeight.fValue;
	} else if (auto_width && auto_height) {
		/* see CSS2.1 Spec 10.4: Minimum and maximum widths */
		/* apply 'min-width' and 'max-width' rules */
		if (width > inout_info->fMaxWidth.fValue) {
			if (height > inout_info->fMaxHeight.fValue) {
				adjust_len = slim_www_adjust_coord2(inout_info->fMaxHeight.fValue, width, height);
				if (inout_info->fMaxWidth.fValue <= adjust_len) {
					/* Constraint Violation: (w > max-width) and (h > max-height),
						 where (max-width/w <= max-height/h) */
					height = slim_www_adjust_coord2(inout_info->fMaxWidth.fValue, height, width);
					if (height < inout_info->fMinHeight.fValue)
						height = inout_info->fMinHeight.fValue;
					width = inout_info->fMaxWidth.fValue;
				} else {
					/* Constraint Violation: (w > max-width) and (h > max-height),
						 where (max-width/w > max-height/h) */
					width = adjust_len;
					if (width < inout_info->fMinWidth.fValue)
						width = inout_info->fMinWidth.fValue;
					height = inout_info->fMaxHeight.fValue;
				}
			} else if (height < inout_info->fMinHeight.fValue) {
				/* Constraint Violation: (w > max-width) and (h < min-height) */
				width = inout_info->fMaxWidth.fValue;
				height = inout_info->fMinHeight.fValue;
			} else {
				/* Constraint Violation: w > max-width */
				height = slim_www_adjust_coord2(inout_info->fMaxWidth.fValue, height, width);
				if (height < inout_info->fMinHeight.fValue)
					height = inout_info->fMinHeight.fValue;
				width = inout_info->fMaxWidth.fValue;
			}
		} else if (width < inout_info->fMinWidth.fValue) {
			if (height < inout_info->fMinHeight.fValue) {
				adjust_len = slim_www_adjust_coord2(inout_info->fMinHeight.fValue, width, height);
				if (inout_info->fMinWidth.fValue <= adjust_len) {
					/* Constraint Violation: (w < min-width) and (h < min-height),
						 where (min-width/w <= min-height/h) */
					width = adjust_len;
					if (width > inout_info->fMaxWidth.fValue)
						width = inout_info->fMaxWidth.fValue;
					height = inout_info->fMinHeight.fValue;
				} else {
					/* Constraint Violation: (w < min-width) and (h < min-height),
						 where (min-width/w > min-height/h) */
					height = slim_www_adjust_coord2(inout_info->fMinWidth.fValue, height, width);
					if (height > inout_info->fMaxHeight.fValue)
						height = inout_info->fMaxHeight.fValue;
					width = inout_info->fMinWidth.fValue;
				}
			} else if (height > inout_info->fMaxHeight.fValue) {
				/* Constraint Violation: (w < min-width) and (h > max-height) */
				width = inout_info->fMinWidth.fValue;
				height = inout_info->fMaxHeight.fValue;
			} else {
				/* Constraint Violation: w < min-width */
				height = slim_www_adjust_coord2(inout_info->fMinWidth.fValue, height, width);
				if (height > inout_info->fMaxHeight.fValue)
					height = inout_info->fMaxHeight.fValue;
				width = inout_info->fMinWidth.fValue;
			}
		} else if (height > inout_info->fMaxHeight.fValue) {
			/* Constraint Violation: h > max-height */
			width = slim_www_adjust_coord2(inout_info->fMaxHeight.fValue, width, height);
			if (width < inout_info->fMinWidth.fValue)
				width = inout_info->fMinWidth.fValue;
			height = inout_info->fMaxHeight.fValue;
		} else if (height < inout_info->fMinHeight.fValue) {
			/* Constraint Violation: h < min-height */
			width = slim_www_adjust_coord2(inout_info->fMinHeight.fValue, width, height);
			if (width > inout_info->fMaxWidth.fValue)
				width = inout_info->fMaxWidth.fValue;
			height = inout_info->fMinHeight.fValue;
		} else {
			/* Constraint Violation: none */
			/* do nothing */
		}
	} else if (auto_width) {
		if (height > inout_info->fMaxHeight.fValue)
			height = inout_info->fMaxHeight.fValue;
		if (height < inout_info->fMinHeight.fValue)
			height = inout_info->fMinHeight.fValue;
		/* see CSS2.1 Spec 10.3.2 ('width' is : (intrinsic ratio) * (used height)) */
		width = slim_www_adjust_coord2(height, inout_info->fIntrinsicWidth, inout_info->fIntrinsicHeight);
		if (width > inout_info->fMaxWidth.fValue)
			width = inout_info->fMaxWidth.fValue;
		if (width < inout_info->fMinWidth.fValue)
			width = inout_info->fMinWidth.fValue;
	} else /* if (auto_height) */ {
		if (width > inout_info->fMaxWidth.fValue)
			width = inout_info->fMaxWidth.fValue;
		if (width < inout_info->fMinWidth.fValue)
			width = inout_info->fMinWidth.fValue;
		/* see CSS2.1 Spec 10.6.2: ('height' is: (used width) / (intrinsic ratio)) */
		height = slim_www_adjust_coord2(width, inout_info->fIntrinsicHeight, inout_info->fIntrinsicWidth);
		if (height > inout_info->fMaxHeight.fValue)
			height = inout_info->fMaxHeight.fValue;
		if (height < inout_info->fMinHeight.fValue)
			height = inout_info->fMinHeight.fValue;
	}

	inout_info->fWidth.fValue = width;
	inout_info->fHeight.fValue = height;
}

static slim_bool
TPageEditor_Compute0ReplacedInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_int in_type)
{
	slim_pix inline_pix, parent_pix, image_incl_pix, page_font_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item, *parent;
	TEditorItem_Image *image;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TEditorStyle_InlineDisplayEx disp_style_ex, *p_disp_style_ex;
	TEditorStyle_InlineDisplayEx *parent_display_ex;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TElementStyle *cur_style;
	TPageDepot *depot;
	TPageInclusion_Image *image_incl;
	TPageFont *page_font;
	slim_int width0, height0, width, height, wunit, hunit, err, e;
	slim_bool need_open;

	depot = TPageEditor_PageDepot(self);

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	parent_pix = TPageEditor_ParentItem(self, inline_pix); SLIM_ASSERT(parent_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	parent = TPageEditor_LockItem(self, parent_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);

	page_font_pix = TElementStyleReader_PageFont(&reader);
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	p_style_ex->fPageFont = page_font_pix;
	p_style_ex->fAWSFont = page_font->fAWSFont;
	TPageDepot_UnlocateItem(depot, page_font_pix);
	inline_item->fDisplayStyle.fColor = TElementStyleReader_Color(&reader);
	inline_item->fDisplayStyle.fUnderlineColor = SLIM_COLOR_TRANSPARENT;
	inline_item->fDisplayStyle.fTextDecor = parent->fDisplayStyle.fTextDecor;
	p_style_ex->fDescent = 0;
	/* inline_item->fV = 0; // fV should be preserved when called from TPageEditor_ComputeElementStyle()... */

	TElementStyleReader_BorderWidth(&reader, p_style_ex->fBorderWidth, TBrowserPane_Mag(self->fPane));
	p_style_ex->fWhiteSpace = TElementStyleReader_WhiteSpace(&reader);
	p_style_ex->fLetterSpacing = 0;
	p_style_ex->fWordSpacing = 0;
	p_style_ex->fWidth = -1;
	p_style_ex->fHeight = -1;
	p_style_ex->fRelX = p_style_ex->fRelY = 0;
	p_style_ex->fDirection = TElementStyleReader_Direction(&reader);
	p_style_ex->fUnicodeBidi = TElementStyleReader_UnicodeBidi(&reader);

	/* display style ex */
	p_disp_style_ex = TPageEditor_CopyInlineDisplayStyleEx(self, inline_item->fDisplayStyleEx, &disp_style_ex);
	parent_display_ex = TPageEditor_LockInlineDisplayStyleEx(self, parent_pix);

	p_disp_style_ex->fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);
	
#ifdef STB_PATCHES_250
	if(in_type != SLIM_EDITOR_TYPEID_INPUT)
#endif
	{
		err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, &reader,
			&p_disp_style_ex->fBackgroundImage, &p_disp_style_ex->fBackgroundAttachment);
		if (err == SLIM_E_NOMEM)
			goto error_exit;
	}

	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_X,
										 &p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X]);
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_Y,
										 &p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y]);
	p_disp_style_ex->fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(&reader);
	if (p_disp_style_ex->fBackgroundColor == SLIM_COLOR_TRANSPARENT)
		p_disp_style_ex->fOpaqueBGColor = parent_display_ex->fOpaqueBGColor;
	else
		p_disp_style_ex->fOpaqueBGColor = p_disp_style_ex->fBackgroundColor;
	TElementStyleReader_BorderColor(&reader, p_disp_style_ex->fBorderColor);
	TElementStyleReader_BorderStyle(&reader, p_disp_style_ex->fBorderStyle);
	p_disp_style_ex->fOutlineStyle = TElementStyleReader_OutlineStyle(&reader);
	if (p_disp_style_ex->fOutlineStyle == SLIM_STYLE_ENUM_NONE) {
		p_disp_style_ex->fOutlineWidth = 0;
	} else {
		p_disp_style_ex->fOutlineWidth = TElementStyleReader_OutlineWidth(&reader, TBrowserPane_Mag(self->fPane));
	}
	p_disp_style_ex->fOutlineOffset = TElementStyleReader_OutlineOffset(&reader);
	TElementStyleReader_OutlineColor(&reader, &e, &p_disp_style_ex->fOutlineColor);
	p_disp_style_ex->fOverlineColor = SLIM_COLOR_TRANSPARENT;
	p_disp_style_ex->fLineThroughColor = SLIM_COLOR_TRANSPARENT;
	p_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);

	/* check image size is fixed */
	if (in_type == SLIM_EDITOR_TYPEID_IMAGE) {
		if (inline_item->fParagraphItem != slim_pix_nil
				&& TPageEditor_ItemTypeID(self, inline_item->fParagraphItem) == SLIM_EDITOR_TYPEID_IMAGE) {
					/* Ugh!: too defensive; should check caller code and change it to assert */

			image = TPageEditor_LockItem(self, inline_item->fParagraphItem);

			image_incl_pix = TPageDepot_ParentItem(depot, image->fPageImage);
			image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
			need_open = (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN);
			TPageDepot_UnlocateItem(depot, image_incl_pix);

			image->fEditorImageFlag &=
				~(SLIM_EDITOR_IMAGE_SIZE_SPECIFIED|SLIM_EDITOR_IMAGE_WIDTH_SPECIFIED|SLIM_EDITOR_IMAGE_HEIGHT_SPECIFIED|
				  SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER|SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER);
			if (!(need_open && TBrowserPane_ImageRectAlt(self->fPane))) {
				width = TElementStyleReader_Width(&reader, &wunit);
				height = TElementStyleReader_Height(&reader, &hunit);
				if (width != -1)
					image->fEditorImageFlag |= SLIM_EDITOR_IMAGE_WIDTH_SPECIFIED;
				if (height != -1)
					image->fEditorImageFlag |= SLIM_EDITOR_IMAGE_HEIGHT_SPECIFIED;
				if (width != -1 && height != -1)
					image->fEditorImageFlag |= SLIM_EDITOR_IMAGE_SIZE_SPECIFIED;
			}
			image->fEditorImageFlag |=
				TPageDepot_ImageSize(depot, image->fPageImage, &width0, &height0);

			TPageEditor_UnlockItem(self, inline_item->fParagraphItem);
		}
	}
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockInlineDisplayStyleEx(self, parent_pix);

	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);
	TPageEditor_UpdateInlineDisplayStyleEx(self, &inline_item->fDisplayStyleEx, p_disp_style_ex);

	TPageEditor_UnlockItem(self, parent_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;

error_exit:
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, parent_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_false;
}

#define SLIM_EDITOR_DEFAULT_PROG_WIDTH (100)
#define SLIM_EDITOR_DEFAULT_PROG_HIGHT (16)

slim_bool
TPageEditor_Compute1ReplacedInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_int in_type)
{
	slim_pix inline_pix, page_input_pix, page_frame_pix, page_font_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Input *input;
	TEditorItem_IFrame *iframe;
	TPageInput_Replaced *page_input;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_int unit, line_height, numer, denom;
	slim_int width, intrinsic_width;
	slim_int height, intrinsic_height;
	TBrowserPane *pane;
	TPageDepot *depot;
	TPageFont *page_font;
	TPageFrame *page_frame;
	TElementStyleReader reader;
	TEditorReplacedInfo info;
#ifdef SLIM_CONFIG_USE_MEDIA
	TEditorItem_Embed *embed;
	slim_pix page_embed_pix;
	TPageEmbed *page_embed;
	TNSPlugin_Instance *plugin_instance;
#endif /* SLIM_CONFIG_USE_MEDIA */

	depot = TPageEditor_PageDepot(self);

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Locate(&reader, cur_style, style_class);

	intrinsic_width = intrinsic_height = 0;
	switch (in_type) {
	case SLIM_EDITOR_TYPEID_INPUT:
		input = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_input_pix = input->fPageInput;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		if (page_input_pix != slim_pix_nil) {
			page_input = TPageDepot_LocateItem(depot, page_input_pix);
			intrinsic_width = page_input->fNaturalWidth;
			intrinsic_height = page_input->fNaturalHeight;
			TPageDepot_UnlocateItem(depot, page_input_pix);
		}
		break;
	case SLIM_EDITOR_TYPEID_PROGRESS:
		intrinsic_width = SLIM_EDITOR_DEFAULT_PROG_WIDTH;
		intrinsic_height = SLIM_EDITOR_DEFAULT_PROG_HIGHT;
		break;
	case SLIM_EDITOR_TYPEID_IFRAME:
		intrinsic_width = self->fClass->fDefaultIFrameWidth;
		intrinsic_height = self->fClass->fDefaultIFrameHeight;
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			intrinsic_width = TBrowserPane_MagToExternal(self->fPane, intrinsic_width);
			intrinsic_height = TBrowserPane_MagToExternal(self->fPane, intrinsic_height);
		}
		break;
	case SLIM_EDITOR_TYPEID_EMBED:
#ifndef SLIM_CONFIG_USE_MEDIA
		intrinsic_width = self->fClass->fDefaultEmbedWidth;
		intrinsic_height = self->fClass->fDefaultEmbedHeight;
#else
		embed = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_embed_pix = embed->fPageEmbed;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		if (page_embed_pix != slim_pix_nil) {
			page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
			plugin_instance = TNSPlugin_LocateItem(TPageEditor_NSPlugin(self), page_embed->fPluginPix);
			intrinsic_width = plugin_instance->fIntrinsicWidth;
			intrinsic_height = plugin_instance->fIntrinsicHeight;
			TNSPlugin_UnlocateItem(TPageEditor_NSPlugin(self), page_embed->fPluginPix);
			TPageDepot_UnlocateItem(depot, page_embed_pix);
		}
#endif /* !SLIM_CONFIG_USE_MEDIA */
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			intrinsic_width = TBrowserPane_MagToExternal(self->fPane, intrinsic_width);
			intrinsic_height = TBrowserPane_MagToExternal(self->fPane, intrinsic_height);
		}
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		intrinsic_width = self->fClass->fDefaultCanvasWidth;
		intrinsic_height = self->fClass->fDefaultCanvasHeight;
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			intrinsic_width = TBrowserPane_MagToExternal(self->fPane, intrinsic_width);
			intrinsic_height = TBrowserPane_MagToExternal(self->fPane, intrinsic_height);
		}
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	default:
		break;
	}

	info.fIntrinsicWidth = intrinsic_width;
	info.fIntrinsicHeight = intrinsic_height;
	info.fContainingWidth = -1;
	info.fContainingHeight = -1;
	info.fKeepAspect = slim_false;
	TPageEditor_Prepare1ReplacedInlineSize(self, &reader, in_type, &info);
	TPageEditor_ResolveReplacedInlineSizeConstraint(self, &info);
	width = info.fWidth.fValue;
	height = info.fHeight.fValue;

	if (in_type == SLIM_EDITOR_TYPEID_IFRAME) {
		iframe = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_frame_pix = iframe->fPageFrame;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		page_frame = TPageDepot_LocateItem(depot, page_frame_pix);
		if (page_frame->fBrowserPane) {
			pane = TBrowserWindow_SelectedPane(self->fPane->fBrowserWindow);
			if (!pane || pane != page_frame->fBrowserPane) {
				if (page_frame->fForcedWidth >= 0)
					width = page_frame->fForcedWidth;
				if (page_frame->fForcedHeight >= 0)
					height = page_frame->fForcedHeight;
			}
		}
		if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FILL_WIDTH) {
			width = TPageLayout_RootBlockWidth(self->fPageLayout);
		}
		TPageDepot_UnlocateItem(depot, page_frame_pix);
	}

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);

	PageEditor_ComputeMargin0(&reader, p_style_ex->fMargin);
	PageEditor_ComputePadding0(&reader, p_style_ex->fPadding);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, slim_nil, p_style_ex->fMargin, p_style_ex->fPadding, slim_nil);
	p_style_ex->fWidth = width;
	p_style_ex->fHeight = height;
	p_style_ex->fLineHeight = height + p_style_ex->fMargin[SLIM_STYLE_TOP]
		+ p_style_ex->fBorderWidth[SLIM_STYLE_TOP] + p_style_ex->fPadding[SLIM_STYLE_TOP]
		+ p_style_ex->fPadding[SLIM_STYLE_BOTTOM] + p_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
		+ p_style_ex->fMargin[SLIM_STYLE_BOTTOM];
	p_style_ex->fAscent = p_style_ex->fLineHeight;
	TElementStyleReader_VerticalAlign(&reader, &p_style_ex->fVerticalAlignEnum, &p_style_ex->fVerticalAlignPx, &unit);
	if (p_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_ANON && unit == SLIM_STYLE_UNIT_PERCENT) {
		page_font_pix = p_style_ex->fPageFont;
		if (page_font_pix == slim_pix_nil) {			
			page_font_pix = TPageDepot_DefaultPageFont(depot);
		}
		page_font = TPageDepot_LocateItem(depot, page_font_pix);
		if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
			PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		} else {
			TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		}
		if (line_height == -1) {
			if (page_font->fFontMetricsInfo.fHeight >= 0) {
				line_height = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				line_height = slim_www_adjust_coord2(
					SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
					SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
			} else {
				line_height = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
			}
		}
		TPageDepot_UnlocateItem(depot, page_font_pix);
		p_style_ex->fVerticalAlignPx = slim_www_adjust_coord2(line_height,
			p_style_ex->fVerticalAlignPx, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

static slim_bool
TPageEditor_Compute2ReplacedInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_int in_type, slim_bool *out_need_remand)
{
	slim_pix inline_pix, para_pix, block_pix, cont_pix, page_font_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorStyle_InlineEx style_ex, *p_style_ex, dummy_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_int unit;
	slim_int width, width100, intrinsic_width;
	slim_int height, height100, intrinsic_height;
	TEditorItem_Block *block;
	TElementStyleReader reader;
	TPageDepot *depot;
	slim_pix page_input_pix, page_frame_pix, plugin_pix, page_prog_pix;
	TEditorItem_Input *input;
	TPageInput_Replaced *page_input;
	TEditorItem_IFrame *iframe;
	TPageFrame *page_frame;
	TPageEmbed *page_embed;
	TPageFont *page_font;
	TAWSInterface *awsif;
	TBrowserPane *pane;
	TNSPlugin *plugin;
	TEditorItem_Embed *embed;
	slim_int forced_width, forced_height;
	slim_int width_save, height_save, forced_width_save, forced_height_save;
	slim_int line_height, numer, denom;
	slim_bool need_remand = slim_false;
	TEditorReplacedInfo info;
#ifdef SLIM_CONFIG_USE_CANVAS
	TEditorItem_Canvas *canvas;
	TPageCanvas *page_canvas;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	slim_pix page_embed_pix;
	TNSPlugin_Instance *plugin_instance;
#endif /* SLIM_CONFIG_USE_MEDIA */
	TAWSControl control;
	TPageInputValue value;
	TEditorItem_Prog *prog;
	TPageProg *page_prog;

	depot = TPageEditor_PageDepot(self);
	awsif = TPageEditor_AWSIF(self);
	plugin = TPageEditor_NSPlugin(self);
	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	para_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	TPageEditor_ContainingBlockSize(self, in_element_pix, &width100, &height100, &cont_pix);
	if (TBrowserPane_IsFitIntoPane(self->fPane)) {
		block_pix = TPageEditor_ParentItem(self, para_pix);
		block = TPageEditor_LocateItem(self, block_pix);
		if (!(block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED)) {
			width100 = TPageEditor_CalcAvailWidthForReplacedInline(self, block_pix, inline_item->fParagraphItem);
		}
		TPageEditor_UnlocateItem(self, block_pix);
	}
	/* W A R N I N G: width100, height100 can be -1 (auto-size) */

	intrinsic_width = intrinsic_height = 0;
	switch(in_type) {
	case SLIM_EDITOR_TYPEID_INPUT:
		input = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_input_pix = input->fPageInput;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		if (page_input_pix) {
			page_input = TPageDepot_LocateItem(depot, page_input_pix);
			intrinsic_width = page_input->fNaturalWidth;
			intrinsic_height = page_input->fNaturalHeight;
			TPageDepot_UnlocateItem(depot, page_input_pix);
		}
		break;
	case SLIM_EDITOR_TYPEID_PROGRESS:
		intrinsic_width = SLIM_EDITOR_DEFAULT_PROG_WIDTH;
		intrinsic_height = SLIM_EDITOR_DEFAULT_PROG_HIGHT;
		break;
	case SLIM_EDITOR_TYPEID_IFRAME:
		intrinsic_width = self->fClass->fDefaultIFrameWidth;
		intrinsic_height = self->fClass->fDefaultIFrameHeight;
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			intrinsic_width = TBrowserPane_MagToExternal(self->fPane, intrinsic_width);
			intrinsic_height = TBrowserPane_MagToExternal(self->fPane, intrinsic_height);
		}
		break;
	case SLIM_EDITOR_TYPEID_EMBED:
#ifndef SLIM_CONFIG_USE_MEDIA
		intrinsic_width = self->fClass->fDefaultIFrameWidth;
		intrinsic_height = self->fClass->fDefaultIFrameHeight;
#else
		embed = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_embed_pix = embed->fPageEmbed;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		if (page_embed_pix) {
			TPageEditor *editor;
			page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
			plugin_instance = TNSPlugin_LocateItem(TPageEditor_NSPlugin(self), page_embed->fPluginPix);

			editor = TPageDepot_PageEditor(depot);
			intrinsic_width = editor->fClass->fDefaultEmbedWidth;
			intrinsic_height = editor->fClass->fDefaultEmbedHeight;

			TNSPlugin_UnlocateItem(TPageEditor_NSPlugin(self), page_embed->fPluginPix);
			TPageDepot_UnlocateItem(depot, page_embed_pix);
		}
#endif /* !SLIM_CONFIG_USE_MEDIA */
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			intrinsic_width = TBrowserPane_MagToExternal(self->fPane, intrinsic_width);
			intrinsic_height = TBrowserPane_MagToExternal(self->fPane, intrinsic_height);
		}
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		intrinsic_width = self->fClass->fDefaultCanvasWidth;
		intrinsic_height = self->fClass->fDefaultCanvasHeight;
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			intrinsic_width = TBrowserPane_MagToExternal(self->fPane, intrinsic_width);
			intrinsic_height = TBrowserPane_MagToExternal(self->fPane, intrinsic_height);
		}
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	default:
		break;
	}

	info.fIntrinsicWidth = intrinsic_width;
	info.fIntrinsicHeight = intrinsic_height;
	info.fContainingWidth = width100;
	info.fContainingHeight = height100;
	info.fKeepAspect = slim_false;
	TPageEditor_Prepare2ReplacedInlineSize(self, &reader, cont_pix, in_type, &info);
	width100 = info.fContainingWidth;
	height100 = info.fContainingHeight;

	TPageEditor_ResolveReplacedInlineSizeConstraint(self, &info);
	width = info.fWidth.fValue;
	height = info.fHeight.fValue;

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);
	if (in_type != SLIM_EDITOR_TYPEID_IFRAME) {
		TPageEditor_ComputeReplacedStyleX(self, &reader, width100, para_pix,
			element->fBindType, in_type, &width, &height, p_style_ex);
	}
	page_font_pix = p_style_ex->fPageFont;
	if (page_font_pix == slim_pix_nil) {
		page_font_pix = TPageDepot_DefaultPageFont(depot);
	}

	switch (in_type) {
	case SLIM_EDITOR_TYPEID_INPUT:
		input = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_input_pix = input->fPageInput;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		if (page_input_pix) {
			pane = self->fPane;
			page_input = TPageDepot_LocateItem(depot, page_input_pix);
			control = page_input->fAWSControl;
			TPageDepot_UnlocateItem(depot, page_input_pix);
			if (control) {
#ifdef SLIM_CONFIG_USE_INPUT_LINEHEIGHT_EXPERIMENTAL
				TStyleTuple *tuple;
				TPageFont *input_font;
				slim_int input_lineheight, input_numer, input_denom;
				
				tuple = TElementStyleReader_FindTuple(&reader, SLIM_STYLE_NAME_LINE_HEIGHT);
				if (tuple) {
					input_font = TPageDepot_LocateItem(depot, page_font_pix);
					TElementStyleReader_LineHeight(&reader, input_font->fFontMetricsInfo.fLineHeight,
												   &input_lineheight, &input_numer, &input_denom);
					if (input_lineheight == -1) {
						if (input_font->fFontMetricsInfo.fHeight >= 0) {
							input_lineheight = slim_www_adjust_coord2(input_font->fFontMetricsInfo.fHeight, input_numer, input_denom);
						} else if (input_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
							input_lineheight = slim_www_adjust_coord2(SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)input_font->fActualSize), input_numer, SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)input_font->fActualSize) * input_denom);
						} else {
							input_lineheight = slim_www_adjust_coord2((slim_int)input_font->fActualSize, input_numer, input_denom);
						}
					}
					TPageDepot_UnlocateItem(depot, page_font_pix);
					if (input_lineheight > 0) {
						value.fValueType = SLIM_PAGEINPUT_STYLE_LINEHEIGHT;
						value.u.fLineHeight = input_lineheight;
						TBrowserPane_AWSSetControlValue(pane, control, &value);
					}
				}
#endif
				value.fValueType = SLIM_PAGEINPUT_STYLE_SIZE;
				TBrowserPane_AWSGetControlValue(pane, control, &value);
				if (value.u.fSize.fWidth != width || value.u.fSize.fHeight != height) {
					value.u.fSize.fWidth = width;
					value.u.fSize.fHeight = height;
					TBrowserPane_AWSSetControlValue(pane, control, &value);
					TBrowserPane_AWSGetControlValue(pane, control, &value);
					width = value.u.fSize.fWidth;
					height = value.u.fSize.fHeight;
				}
				value.fValueType = SLIM_PAGEINPUT_STYLE_OVERFLOW;
				TElementStyleReader_OverflowXY(&reader, &value.u.fOverflow.fOverflowX, &value.u.fOverflow.fOverflowY);
				TBrowserPane_AWSSetControlValue(pane, control, &value);
				value.fValueType = SLIM_PAGEINPUT_STYLE_TEXTALIGN;
				value.u.fTextAlign = TElementStyleReader_TextAlign(&reader);
				TBrowserPane_AWSSetControlValue(pane, control, &value);
			}
			page_input = TPageDepot_LocateItem(depot, page_input_pix);
			page_input->fWidth = width;
			page_input->fHeight = height;
			TPageDepot_UnlocateItem(depot, page_input_pix);
		}
		break;
	case SLIM_EDITOR_TYPEID_IFRAME:
		iframe = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_frame_pix = iframe->fPageFrame;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);

		page_frame = TPageDepot_LockItem(depot, page_frame_pix);
		page_frame->fFrameFlag &= ~(SLIM_PAGEFRAME_FLAG_ZERO_WIDTH|SLIM_PAGEFRAME_FLAG_ZERO_HEIGHT);
		if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE) {
			if (info.fSpecifiedWidthIsZero)
				page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ZERO_WIDTH;
			if (info.fSpecifiedHeightIsZero)
				page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_ZERO_HEIGHT;
		}
		if (page_frame->fForcedWidth >= 0) {
			forced_width = page_frame->fForcedWidth;
		} else if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FILL_WIDTH) {
			forced_width = TPageLayout_RootBlockWidth(self->fPageLayout);
		} else if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME) {
			forced_width = width100;
		} else {
			forced_width = width;
		}
		if (page_frame->fForcedHeight >= 0) {
			forced_height = page_frame->fForcedHeight;
		} else if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME) {
			forced_height = height100;
		} else {
			forced_height = height;
		}
		width_save = width;
		height_save = height;
		forced_width_save = forced_width;
		forced_height_save = forced_height;
		if (forced_width == width && forced_height == height) {
			TPageEditor_ComputeReplacedStyleX(self, &reader, width100, para_pix,
				element->fBindType, in_type, &width, &height, p_style_ex);
			page_frame->fComputedWidth = width;
			page_frame->fComputedHeight = height;
		} else {
			dummy_style_ex = *p_style_ex;
			TPageEditor_ComputeReplacedStyleX(self, &reader, width100, para_pix,
				element->fBindType, in_type, &width, &height, &dummy_style_ex);
			TPageEditor_ComputeReplacedStyleX(self, &reader, width100, para_pix,
				element->fBindType, in_type, &forced_width, &forced_height, p_style_ex);
			page_frame->fComputedWidth = width;
			page_frame->fComputedHeight = height;
			width = forced_width;
			height = forced_height;
		}
		if (page_frame->fBrowserPane) {
			pane = TBrowserWindow_SelectedPane(self->fPane->fBrowserWindow);
			if (!pane || pane != page_frame->fBrowserPane) {
				SLIM_LOG_FUNCENTER(AWS, ResizeInsidePane, page_frame->fBrowserPane->fAWSPane, ("width=%d height=%d", width, height));
				(*awsif->fResizeInsidePaneProc)(page_frame->fBrowserPane->fAWSSplitter, page_frame->fBrowserPane->fAWSPane, width, height);
				SLIM_LOG_FUNCEXIT((""));
				page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_DESELECTING;	/* deselecting iframe is done (original size is restored) */
				if (page_frame->fForcedWidth >= 0) {
					forced_width = page_frame->fForcedWidth;
				} else if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FILL_WIDTH) {
					forced_width = TPageLayout_RootBlockWidth(self->fPageLayout);
				} else if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME) {
					forced_width = width100;
				} else {
					forced_width = width_save;
				}
				if (page_frame->fForcedHeight >= 0) {
					forced_height = page_frame->fForcedHeight;
				} else if (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME) {
					forced_height = height100;
				} else {
					forced_height = height_save;
				}
				need_remand = (forced_width != forced_width_save || forced_height != forced_height_save);
			}
		}
		TPageDepot_UnlockItem(depot, page_frame_pix);
		break;
	case SLIM_EDITOR_TYPEID_EMBED:
		embed = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_embed = TPageDepot_LocateItem(depot, embed->fPageEmbed);
		plugin_pix = page_embed->fPluginPix;
		TPageDepot_UnlocateItem(depot, embed->fPageEmbed);
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		TNSPlugin_ResizeWindow(plugin, plugin_pix, width, height);
		break;
#ifdef SLIM_CONFIG_USE_CANVAS
	case SLIM_EDITOR_TYPEID_CANVAS:
		canvas = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_canvas = TPageDepot_LocateItem(depot, canvas->fPageCanvas);
		if (page_canvas->fWidth < 0) {
			width = 0;
		}
		if (page_canvas->fHeight < 0) {
			height = 0;
		}
		TPageDepot_UnlocateItem(depot, canvas->fPageCanvas);
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
		break;
#endif /* SLIM_CONFIG_USE_CANVAS */
	case SLIM_EDITOR_TYPEID_PROGRESS:
		prog = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
		page_prog_pix = prog->fPageProg;
		TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);

		page_prog = TPageDepot_LockItem(depot, page_prog_pix);
		control = page_prog->fAWSControl;
		TPageDepot_UnlockItem(depot, page_prog_pix);

		if (control) {
			pane = self->fPane;
			value.fValueType = SLIM_PAGEINPUT_STYLE_SIZE;
			TBrowserPane_AWSGetControlValue(pane, control, &value);
			if (value.u.fSize.fWidth != width || value.u.fSize.fHeight != height) {
				value.u.fSize.fWidth = width;
				value.u.fSize.fHeight = height;
				TBrowserPane_AWSSetControlValue(pane, control, &value);
				TBrowserPane_AWSGetControlValue(pane, control, &value);
				width = value.u.fSize.fWidth;
				height = value.u.fSize.fHeight;
			}
		}
		break;
	default:
		break;
	}

	p_style_ex->fWidth = width;
	p_style_ex->fHeight = height;
	p_style_ex->fLineHeight = height + p_style_ex->fMargin[SLIM_STYLE_TOP]
		+ p_style_ex->fBorderWidth[SLIM_STYLE_TOP] + p_style_ex->fPadding[SLIM_STYLE_TOP]
		+ p_style_ex->fPadding[SLIM_STYLE_BOTTOM] + p_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
		+ p_style_ex->fMargin[SLIM_STYLE_BOTTOM];
	p_style_ex->fAscent = p_style_ex->fLineHeight;
	TElementStyleReader_VerticalAlign(&reader, &p_style_ex->fVerticalAlignEnum, &p_style_ex->fVerticalAlignPx, &unit);

	if (p_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_ANON && unit == SLIM_STYLE_UNIT_PERCENT) {
		page_font = TPageDepot_LocateItem(depot, page_font_pix);
		if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
			PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		} else {
			TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		}
		if (line_height == -1) {
			if (page_font->fFontMetricsInfo.fHeight >= 0) {
				line_height = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				line_height = slim_www_adjust_coord2(
					SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
					SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
			} else {
				line_height = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
			}
		}
		TPageDepot_UnlocateItem(depot, page_font_pix);
		p_style_ex->fVerticalAlignPx = slim_www_adjust_coord2(line_height,
			p_style_ex->fVerticalAlignPx, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TPageEditor_CalcInlineVPosition(self, inline_pix, TPageEditor_ParentItem(self, inline_pix), p_style_ex);

	TPageEditor_ComputeInlineRelOffset(self, &reader, inline_item, p_style_ex, width100, height100);

	TElementStyleReader_Unlock(&reader);

	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	if (out_need_remand)
		*out_need_remand = need_remand;
	return slim_true;
}

slim_bool
TPageEditor_Compute0ImageInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_IMAGE);
}

slim_bool
TPageEditor_Compute1ImageInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix inline_pix, parent_pix, page_image_pix, image_incl_pix, page_font_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Image *image;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TElementStyle *cur_style;
	TPageDepot *depot;
	TPageFont *page_font;
	TPageInclusion_Image *image_incl;
	slim_int width0, height0, width, height, unit;
	slim_int line_height, numer, denom;
	slim_bool need_open, keep_aspect;
	TEditorReplacedInfo info;

	depot = TPageEditor_PageDepot(self);

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	parent_pix = TPageEditor_ParentItem(self, inline_pix); SLIM_ASSERT(parent_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	image = TPageEditor_LockItem(self, inline_item->fParagraphItem);

	page_image_pix = image->fPageImage;
	image_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
	image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
	need_open = (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN);
	TPageDepot_UnlocateItem(depot, image_incl_pix);

	image->fEditorImageFlag &=
		~(SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER|SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER);
	image->fEditorImageFlag |= 
		TPageDepot_ImageSize(depot, page_image_pix, &width0, &height0);
	if (image->fEditorImageFlag & (SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_SIZE_SPECIFIED)) {
		keep_aspect = slim_true;
	} else {
		keep_aspect = slim_false;
	}

	TPageEditor_UnlockItem(self, inline_item->fParagraphItem);

	if (need_open && TBrowserPane_ImageRectAlt(self->fPane)) {
		SLIM_ASSERT(!keep_aspect);
		info.fWidth.fValue = width0;
		info.fHeight.fValue = height0;
		info.fWidth.fUnit = info.fHeight.fUnit = SLIM_STYLE_UNIT_PX;
		info.fMinWidth.fValue = info.fMinHeight.fValue = 0;
		info.fMaxWidth.fValue = info.fMaxHeight.fValue = SLIM_INT_MAX;
		info.fMinWidth.fUnit = info.fMaxWidth.fUnit = info.fMinHeight.fUnit = info.fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	} else {
		info.fIntrinsicWidth = width0;
		info.fIntrinsicHeight = height0;
		info.fContainingWidth = -1;
		info.fContainingHeight = -1;
		info.fKeepAspect = keep_aspect;
		TPageEditor_Prepare1ReplacedInlineSize(self, &reader, SLIM_EDITOR_TYPEID_IMAGE, &info);
		TPageEditor_ResolveReplacedInlineSizeConstraint(self, &info);
	}

	/* adjust image size */
	TPageEditor_PostAdjustImageSize(self, &info);
	width = info.fWidth.fValue;
	height = info.fHeight.fValue;

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);

	PageEditor_ComputeMargin0(&reader, p_style_ex->fMargin);
	PageEditor_ComputePadding0(&reader, p_style_ex->fPadding);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, slim_nil, p_style_ex->fMargin, p_style_ex->fPadding, slim_nil);
	p_style_ex->fWidth = width;
	p_style_ex->fHeight = height;
	p_style_ex->fLineHeight = height + p_style_ex->fMargin[SLIM_STYLE_TOP]
		+ p_style_ex->fBorderWidth[SLIM_STYLE_TOP] + p_style_ex->fPadding[SLIM_STYLE_TOP]
		+ p_style_ex->fPadding[SLIM_STYLE_BOTTOM] + p_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
		+ p_style_ex->fMargin[SLIM_STYLE_BOTTOM];
	p_style_ex->fAscent = p_style_ex->fLineHeight;
	TElementStyleReader_VerticalAlign(&reader, &p_style_ex->fVerticalAlignEnum, &p_style_ex->fVerticalAlignPx, &unit);
	page_font_pix = p_style_ex->fPageFont;
	if (page_font_pix == slim_pix_nil) {
		page_font_pix = TPageDepot_DefaultPageFont(depot);
	}
	if (p_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_ANON && unit == SLIM_STYLE_UNIT_PERCENT) {
		page_font = TPageDepot_LocateItem(depot, page_font_pix);
		if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
			PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		} else {
			TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		}
		if (line_height == -1) {
			if (page_font->fFontMetricsInfo.fHeight >= 0) {
				line_height = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				line_height = slim_www_adjust_coord2(
					SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
					SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
			} else {
				line_height = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
			}
		}
		TPageDepot_UnlocateItem(depot, page_font_pix);
		p_style_ex->fVerticalAlignPx = slim_www_adjust_coord2(line_height,
			p_style_ex->fVerticalAlignPx, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TElementStyleReader_Unlock(&reader);

	TPageEditor_CalcInlineVPosition(self, inline_pix, parent_pix, p_style_ex);
	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute2ImageInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix inline_pix, page_image_pix, image_incl_pix, para_pix, block_pix, cont_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Image *image;
	TEditorItem_Block *block;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TElementStyle *cur_style;
	TPageDepot *depot;
	TPageImage *page_image;
	TPageFont *page_font;
	TPageInclusion_Image *image_incl;
	slim_int width0, height0, width, height, unit, width100, height100, w;
	slim_int line_height, numer, denom;
	slim_bool need_open, keep_aspect;
	slim_pix fb_pix;
	TEditorItem_FloatBase *fb;
	TEditorReplacedInfo info;
	slim_pix page_font_pix;

	depot = TPageEditor_PageDepot(self);

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	para_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	TPageEditor_ContainingBlockSize(self, in_element_pix, &width100, &height100, &cont_pix);
	if (TBrowserPane_IsFitIntoPane(self->fPane)){
		block_pix = TPageEditor_ParentItem(self, para_pix);
		block = TPageEditor_LocateItem(self, block_pix);
		if (!(block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED)) {
			width100 = TPageEditor_CalcAvailWidthForReplacedInline(self, block_pix, inline_item->fParagraphItem);
		}
		TPageEditor_UnlocateItem(self, block_pix);
	}
	/* W A R N I N G: width100, height100 can be -1 (auto-size) */

	image = TPageEditor_LockItem(self, inline_item->fParagraphItem);

	page_image_pix = image->fPageImage;
	image_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
	image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
	need_open = (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN);
	TPageDepot_UnlocateItem(depot, image_incl_pix);

	image->fEditorImageFlag &=
		~(SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER|SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER);
	image->fEditorImageFlag |= 
		TPageDepot_ImageSize(depot, page_image_pix, &width0, &height0);
	if (image->fEditorImageFlag & (SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_SIZE_SPECIFIED)) {
		keep_aspect = slim_true;
	} else {
		keep_aspect = slim_false;
	}

	TPageEditor_UnlockItem(self, inline_item->fParagraphItem);

	if (need_open && TBrowserPane_ImageRectAlt(self->fPane)) {
		info.fWidth.fValue = width0;
		info.fHeight.fValue = height0;
		info.fWidth.fUnit = info.fHeight.fUnit = SLIM_STYLE_UNIT_PX;
		info.fMinWidth.fValue = info.fMinHeight.fValue = 0;
		info.fMaxWidth.fValue = info.fMaxHeight.fValue = SLIM_INT_MAX;
		info.fMinWidth.fUnit = info.fMaxWidth.fUnit = info.fMinHeight.fUnit = info.fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	} else {
		info.fIntrinsicWidth = width0;
		info.fIntrinsicHeight = height0;
		info.fContainingWidth = width100;
		info.fContainingHeight = height100;
		info.fKeepAspect = keep_aspect;
		TPageEditor_Prepare2ReplacedInlineSize(self, &reader, cont_pix, SLIM_EDITOR_TYPEID_IMAGE, &info);
		width100 = info.fContainingWidth;
		height100 = info.fContainingHeight;
		TPageEditor_ResolveReplacedInlineSizeConstraint(self, &info);
	}
	width = info.fWidth.fValue;
	height = info.fHeight.fValue;

	page_image = TPageDepot_LocateItem(depot, page_image_pix);
	page_image->fDocWidth = width;
	page_image->fDocHeight = height;
	TPageDepot_UnlocateItem(depot, page_image_pix);

	/* adjust image size */
	TPageEditor_PostAdjustImageSize(self, &info);
	width = info.fWidth.fValue;
	height = info.fHeight.fValue;

	/* style ex */
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);

	if (width100 < 0)
		w = 0;	/* Ugh!: use view port or table cell width? */
	else
		w = width100;

	TPageEditor_ComputeReplacedMarginPadding(self, &reader, p_style_ex, w, width, element->fBindType, para_pix);
	if (TBrowserPane_IsFitIntoPane(self->fPane)) {
		slim_int new_width, w_width100;
		slim_pix box_pix;
		TEditorItem_Block *ancestor_block;

		if (p_style_ex->fMargin[SLIM_STYLE_LEFT] < 0)
			p_style_ex->fMargin[SLIM_STYLE_LEFT] = 0;
		if (p_style_ex->fMargin[SLIM_STYLE_RIGHT] < 0)
			p_style_ex->fMargin[SLIM_STYLE_RIGHT] = 0;

		w = p_style_ex->fMargin[SLIM_STYLE_LEFT] + p_style_ex->fMargin[SLIM_STYLE_RIGHT] +
			p_style_ex->fPadding[SLIM_STYLE_LEFT] + p_style_ex->fPadding[SLIM_STYLE_RIGHT] +
			p_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + p_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
		/* margin is weaker than padding strategy */
		w_width100 = width100;
		if (width100 <= 0)	/* Ugh!: "width100 < 0" */ {
			box_pix = TPageEditor_FindAncestor(self, para_pix, SLIM_EDITOR_TYPEID_TCELL);
			if (box_pix) {
				box_pix = TPageEditor_FirstChild(self, box_pix);
				box_pix = TPageEditor_FirstChild(self, box_pix);
				ancestor_block = TPageEditor_LocateItem(self, box_pix);
				w_width100 = ancestor_block->fRect.fWidth;
				TPageEditor_UnlocateItem(self, box_pix);
			} else {
				w_width100 = TPageLayout_RootBlockWidth(self->fPageLayout);
			}
		}
		new_width = width;
		if (width + w > w_width100) {
			new_width = w_width100;
			if (w > 0) {
				new_width = TPageEditor_AdjustBorderMarginPadding(self, w_width100, slim_false, width, SLIM_INT_MAX, p_style_ex->fBorderWidth, p_style_ex->fPadding, p_style_ex->fMargin);
			}
			SLIM_ASSERT(width > 0);
		}
		if (width > 0 && (!need_open || !TBrowserPane_ImageRectAlt(self->fPane))) {
			if (self->fFormattingContext != slim_pix_nil
				&& (self->fFormatCtx.fFormatFlag & SLIM_EDITORCTX_EVENIMAGEHEIGHT)
				&& width + w >= self->fFormatCtx.fTCellMinWidth) {
				if (self->fFormatCtx.fTableImageHeightNumer == -1
					|| self->fFormatCtx.fTableImageHeightDenom == -1) {
					self->fFormatCtx.fTableImageHeightNumer = new_width;
					self->fFormatCtx.fTableImageHeightDenom = width;
				}
				fb_pix = TPageEditor_FindAncestor(self, para_pix, SLIM_EDITOR_TYPEID_FLOATBASE);
				if (fb_pix) {
					fb = TPageEditor_LocateItem(self, fb_pix);
					fb->fFlag |= SLIM_EDITOR_FLOATBASE_NEEDREFORMAT;
					TPageEditor_UnlocateItem(self, fb_pix);
				} else {
					SLIM_ASSERT(slim_false);
				}
				height = slim_www_adjust_coord2(height,
					self->fFormatCtx.fTableImageHeightNumer, self->fFormatCtx.fTableImageHeightDenom);
				self->fFormatCtx.fFormatFlag &= ~SLIM_EDITORCTX_EVENIMAGEHEIGHT;
			} else if (width != new_width && keep_aspect) {
				height = slim_www_adjust_coord2(new_width, height, width);
			}
		}
		width = new_width;
	}

	p_style_ex->fWidth = width;
	p_style_ex->fHeight = height;
	p_style_ex->fLineHeight = height + p_style_ex->fMargin[SLIM_STYLE_TOP]
		+ p_style_ex->fBorderWidth[SLIM_STYLE_TOP] + p_style_ex->fPadding[SLIM_STYLE_TOP]
		+ p_style_ex->fPadding[SLIM_STYLE_BOTTOM] + p_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
		+ p_style_ex->fMargin[SLIM_STYLE_BOTTOM];
	p_style_ex->fAscent = p_style_ex->fLineHeight;
	TElementStyleReader_VerticalAlign(&reader, &p_style_ex->fVerticalAlignEnum, &p_style_ex->fVerticalAlignPx, &unit);
	page_font_pix = p_style_ex->fPageFont;
	if (page_font_pix == slim_pix_nil) {
		page_font_pix = TPageDepot_DefaultPageFont(depot);
	}
	if (p_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_ANON && unit == SLIM_STYLE_UNIT_PERCENT) {
		page_font = TPageDepot_LocateItem(depot, page_font_pix);
		if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
			PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		} else {
			TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		}
		if (line_height == -1) {
			if (page_font->fFontMetricsInfo.fHeight >= 0) {
				line_height = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				line_height = slim_www_adjust_coord2(
					SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
					SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
			} else {
				line_height = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
			}
		}
		TPageDepot_UnlocateItem(depot, page_font_pix);
		p_style_ex->fVerticalAlignPx = slim_www_adjust_coord2(line_height,
			p_style_ex->fVerticalAlignPx, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TPageEditor_CalcInlineVPosition(self, inline_pix, TPageEditor_ParentItem(self, inline_pix), p_style_ex);

	TPageEditor_ComputeInlineRelOffset(self, &reader, inline_item, p_style_ex, width100, height100);

	TElementStyleReader_Unlock(&reader);

	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute0InputInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_INPUT);
}

slim_bool
TPageEditor_Compute1InputInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute1ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_INPUT);
}

slim_bool
TPageEditor_Compute2InputInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute2ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_INPUT, slim_nil);
}

slim_bool
TPageEditor_Compute0InlineBlockInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, fb_pix, ibmark_pix, inline_pix, parent_pix, page_font_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item, *parent;
	TEditorItem_FloatBase *fb;
	TEditorItem_InlineBlockMark *ibmark;
	TPageFont *page_font;
	TPageDepot *depot;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	slim_int bind_type, unit, line_height, numer, denom;

	depot = TPageEditor_PageDepot(self);

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (bind_type == SLIM_EDITOR_BIND_INLINEMARQUEE ||
		bind_type == SLIM_EDITOR_BIND_INLINESCROLL) {
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
	}
	/* inline-block/inline-table/inline-scroll */
	fb_pix = TPageEditor_AncestorFloatBase(self, block_pix);
	fb = TPageEditor_LocateItem(self, fb_pix);
	ibmark_pix = fb->fMark;
	ibmark = TPageEditor_LocateItem(self, ibmark_pix);
	inline_pix = ibmark->fInline;
	TPageEditor_UnlocateItem(self, ibmark_pix);
	TPageEditor_UnlocateItem(self, fb_pix);
	parent_pix = TPageEditor_ParentItem(self, inline_pix); SLIM_ASSERT(parent_pix);

	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	parent = TPageEditor_LockItem(self, parent_pix);
	
	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
	page_font_pix = TElementStyleReader_PageFont(&reader);
	TElementStyleReader_VerticalAlign(&reader, &p_style_ex->fVerticalAlignEnum, &p_style_ex->fVerticalAlignPx, &unit);
	if (p_style_ex->fVerticalAlignEnum == SLIM_STYLE_ENUM_ANON && unit == SLIM_STYLE_UNIT_PERCENT) {
		page_font = TPageDepot_LocateItem(depot, page_font_pix);
		if (TBrowserPane_LineHeightPolicy(self->fPane) == SLIM_PREF_LINEHEIGHTPOLICY_FIT) {
			PageEditor_ComputeFitLineHeight(style_class, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		} else {
			TElementStyleReader_LineHeight(&reader, page_font->fFontMetricsInfo.fLineHeight,
				&line_height, &numer, &denom);
		}
		if (line_height == -1) {
			if (page_font->fFontMetricsInfo.fHeight >= 0) {
				line_height = slim_www_adjust_coord2(page_font->fFontMetricsInfo.fHeight, numer, denom);
			} else if (page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				line_height = slim_www_adjust_coord2(
					SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)page_font->fActualSize), numer,
					SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)page_font->fActualSize) * denom);
			} else {
				line_height = slim_www_adjust_coord2((slim_int)page_font->fActualSize, numer, denom);
			}
		}
		TPageDepot_UnlocateItem(depot, page_font_pix);
		p_style_ex->fVerticalAlignPx = slim_www_adjust_coord2(line_height,
			p_style_ex->fVerticalAlignPx, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TElementStyleReader_Unlocate(&reader);
	p_style_ex->fPageFont = page_font_pix;
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	p_style_ex->fAWSFont = page_font->fAWSFont;
	TPageDepot_UnlocateItem(depot, page_font_pix);
	inline_item->fDisplayStyle.fColor = SLIM_COLOR_BLACK;
	inline_item->fDisplayStyle.fUnderlineColor = SLIM_COLOR_TRANSPARENT;
	inline_item->fDisplayStyle.fTextDecor = parent->fDisplayStyle.fTextDecor;
	p_style_ex->fDescent = 0;
	p_style_ex->fWhiteSpace = TElementStyleReader_WhiteSpace(&reader);
	p_style_ex->fDirection = TElementStyleReader_Direction(&reader);
	p_style_ex->fUnicodeBidi = TElementStyleReader_UnicodeBidi(&reader);
	/* inline_item->fV = 0; // fV should be preserved when called from TPageEditor_ComputeElementStyle()... */
	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, parent_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute1InlineBlockInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return slim_true;
}

slim_bool
TPageEditor_Compute2InlineBlockInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, fb_pix, ibmark_pix, inline_pix;
	TEditorItem_Inline *inline_item;
	TEditorItem_FloatBase *fb;
	TEditorItem_InlineBlockMark *ibmark;
	TEditorItem_Block *block;
	TEditorStyle_InlineEx style_ex, *p_style_ex;
	slim_int bind_type, w, h;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (bind_type == SLIM_EDITOR_BIND_INLINEMARQUEE ||
		bind_type == SLIM_EDITOR_BIND_INLINESCROLL) {
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
		block_pix = TPageEditor_ParentItem(self, block_pix);
	}
	/* inline-block/inline-table/inline-scroll */
	fb_pix = TPageEditor_AncestorFloatBase(self, block_pix);
	fb = TPageEditor_LocateItem(self, fb_pix);
	ibmark_pix = fb->fMark;
	ibmark = TPageEditor_LocateItem(self, ibmark_pix);
	inline_pix = ibmark->fInline;
	TPageEditor_UnlocateItem(self, ibmark_pix);
	TPageEditor_UnlocateItem(self, fb_pix);

	inline_item = TPageEditor_LockItem(self, inline_pix);
	block = TPageEditor_LockItem(self, block_pix);
	w = block->fStyle.fMargin[SLIM_STYLE_LEFT] + block->fRect.fWidth + block->fStyle.fMargin[SLIM_STYLE_RIGHT];
	h = block->fStyle.fMargin[SLIM_STYLE_TOP] + block->fRect.fHeight + block->fStyle.fMargin[SLIM_STYLE_BOTTOM];

	p_style_ex = TPageEditor_CopyInlineStyleEx(self, inline_item->fStyleEx, &style_ex);
	p_style_ex->fWidth = w;
	p_style_ex->fHeight = h;
	p_style_ex->fLineHeight = h;
	p_style_ex->fAscent = p_style_ex->fLineHeight;
	TPageEditor_CalcInlineVPosition(self, inline_pix, TPageEditor_ParentItem(self, inline_pix), p_style_ex);
	TPageEditor_UpdateInlineStyleEx(self, &inline_item->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute0IFrameInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_IFRAME);
}

slim_bool
TPageEditor_Compute1IFrameInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute1ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_IFRAME);
}

slim_bool
TPageEditor_Compute2IFrameInlineStyle(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_remand)
{
	return TPageEditor_Compute2ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_IFRAME, out_need_remand);
}

slim_bool
TPageEditor_Compute0ProgressInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_PROGRESS);
}

slim_bool
TPageEditor_Compute1ProgressInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute1ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_PROGRESS);
}

slim_bool
TPageEditor_Compute2ProgressInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute2ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_PROGRESS, slim_nil);
}

slim_bool
TPageEditor_Compute0EmbedInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_EMBED);
}

slim_bool
TPageEditor_Compute1EmbedInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute1ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_EMBED);
}

slim_bool
TPageEditor_Compute2EmbedInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute2ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_EMBED, slim_nil);
}

#ifdef SLIM_CONFIG_USE_CANVAS
slim_bool
TPageEditor_Compute0CanvasInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_CANVAS);
}

slim_bool
TPageEditor_Compute1CanvasInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute1ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_CANVAS);
}

slim_bool
TPageEditor_Compute2CanvasInlineStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute2ReplacedInlineStyle(self, in_element_pix, SLIM_EDITOR_TYPEID_CANVAS, slim_nil);
}
#endif /* SLIM_CONFIG_USE_CANVAS */

slim_bool
TPageEditor_Compute0LineBreakStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix;
	TEditorItem_Element *element;
	TEditorItem_LineBreak *linebreak;
	TElementStyleReader reader;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) == SLIM_EDITOR_TYPEID_LINEBREAK);
	element = TPageEditor_LocateItem(self, in_element_pix);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	linebreak = TPageEditor_LocateItem(self, box_pix);
	linebreak->fClear = (slim_short)TElementStyleReader_Clear(&reader);
	TPageEditor_UnlocateItem(self, box_pix);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);
	return slim_true;
}
