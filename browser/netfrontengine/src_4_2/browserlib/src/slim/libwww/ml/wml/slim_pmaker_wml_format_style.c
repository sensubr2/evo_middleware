/*
	slim_pmaker_wml_format_style.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

/*****************
 * prepare style *
 *****************/

slim_int
TWMLPageMaker_LookUpCSSStyle(TWMLPageMaker *self, TWMLBoxItem *in_item,
							 slim_pix *out_style_pix)
{
	TPageOutline *outline;
	TxxMLInfo *info;
	slim_pix style_pix, dummy_pix;
	THTMLElementInfo *dummy_token = slim_nil;
	TOutlineNameID nameid;
	slim_int err;

	*out_style_pix = slim_pix_nil;
	if(in_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_E_NOTFOUND;
	switch(TOutlineItem_GetWMLElementInfo((TOutlineItem *)in_item)->fBase.fID){
	case SLIM_TKID_WMLEL_a:
	case SLIM_TKID_WMLEL_anchor:
		dummy_token = SLIM_TOKEN_HTEL_a;
		break;
	case SLIM_TKID_WMLEL_wml:
		/* dummy_token = SLIM_TOKEN_HTEL_body; */
		break;
	}
	if(!dummy_token)
		return SLIM_E_NOTFOUND;

	outline = TPageMaker_PageOutline(self);
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)dummy_token);
	dummy_pix = TPageOutline_NewElement(TPageMaker_PageOutline(self), &nameid, slim_pix_nil, -1);
	if(!dummy_pix)
		return SLIM_E_NOMEM;
	err = TPageMaker_LookUpCSSStyle0(&self->fBase, dummy_pix, slim_pix_nil, &style_pix);
	TPageMaker_RemoveItem(self, dummy_pix);
	if (err != SLIM_E_OK)
		return err;
	*out_style_pix = style_pix;
	return SLIM_E_OK;
}


static slim_int
ElementStyle_ParseSize(slim_char *in_s, slim_int in_len, slim_int *out_unit)
{
	slim_split_ss ss;
	slim_int size;

	size = slim_ss_atoi(in_s, in_len, &ss.s, &ss.len );

	if(out_unit)
		*out_unit = (ss.len > 0 && ss.s[0] == SLIM_C('%')) ?
			SLIM_STYLE_UNIT_PERCENT : SLIM_STYLE_UNIT_PX;

	return size;
}

#define WMLPageMaker_AddStyleAlign(init, al) ElementStyle_Init_AddEnum((init), SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, (al))
#define WMLPageMaker_AddStyleAlignLeft(init) WMLPageMaker_AddStyleAlign((init), SLIM_STYLE_ENUM_LEFT)
#define WMLPageMaker_AddStyleAlignRight(init) WMLPageMaker_AddStyleAlign((init),SLIM_STYLE_ENUM_RIGHT)
#define WMLPageMaker_AddStyleAlignCenter(init) WMLPageMaker_AddStyleAlign((init), SLIM_STYLE_ENUM_CENTER)

#define SLIM_WMLMAKER_STYLE_COLOR_BORDER SLIM_COLOR_RGB(128, 128, 128)
static void
WMLPageMaker_AddStyleBorder( TElementStyleInitializer *style_init, slim_int in_t, slim_int in_b, slim_int in_r, slim_int in_l )
{
		ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, in_t);
		ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_UNIT_PX, in_r);
		ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX,in_b);
		ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, SLIM_STYLE_UNIT_PX, in_l);

		ElementStyle_Init_AddEnum(style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE,	SLIM_STYLE_ENUM_SOLID);
		ElementStyle_Init_AddEnum(style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
		ElementStyle_Init_AddEnum(style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
		ElementStyle_Init_AddEnum(style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);

		ElementStyle_Init_AddColor(style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_WMLMAKER_STYLE_COLOR_BORDER);
		ElementStyle_Init_AddColor(style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_WMLMAKER_STYLE_COLOR_BORDER);
		ElementStyle_Init_AddColor(style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_WMLMAKER_STYLE_COLOR_BORDER);
		ElementStyle_Init_AddColor(style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_WMLMAKER_STYLE_COLOR_BORDER);

}
static void
WMLPageMaker_AddStyleMargin(TElementStyleInitializer *in_style_init, slim_int in_t, slim_int in_b, slim_int in_l, slim_int in_r)
{
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, in_t);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, in_r);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, in_b);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, in_l);
}


static slim_bool
TWMLPageMaker_StyleNone(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleInline(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INLINE);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleBlock(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleBold(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleItalic(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}


static slim_bool
TWMLPageMaker_StyleRoot(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);
	WMLPageMaker_AddStyleMargin(in_style_init, 0, 0, 0, 0);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_RGB(0,0,0));
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_RGB(255,255,255));
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleWML(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_int err;
	slim_pix style_pix;

	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);
	err = TWMLPageMaker_LookUpCSSStyle(self, in_item, &style_pix);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	if (err == SLIM_E_OK)
		TPageDepot_SetCSSStyle(TPageMaker_PageDepot(self), in_style_init, style_pix);
	if (!TPageDepot_IsInvalidCSSStyle(&self->fBase.fPane->fPageDepot, style_pix)) {
		TCSSDict_ReduceLookupEntry(&self->fBase.fPane->fPageDepot.fCSSParser.fDict, style_pix);
	}
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleCard(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_int margin_width, margin_height;

	if( in_pix != self->fSelectedCard ){
		TWMLPageMaker_StyleNone(self, in_pix, in_item, in_style_init );
		return slim_true;
	}

	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);

	if (TPageMaker_PageLayout(self)->fReqMarginWidth != -1)
		margin_width = TPageMaker_PageLayout(self)->fReqMarginWidth;
	else
		margin_width = TPageMaker_Browser(self)->fPref.fCanvasMarginWidth;
	if (TPageMaker_PageLayout(self)->fReqMarginHeight != -1)
		margin_height = TPageMaker_PageLayout(self)->fReqMarginHeight;
	else
		margin_height = TPageMaker_Browser(self)->fPref.fCanvasMarginHeight;

	WMLPageMaker_AddStyleMargin(in_style_init, margin_height, margin_height, margin_width, margin_width);
	return slim_true;
}


static void
set_imgvhspace(TElementStyleInitializer *style_init, slim_char *str, slim_int len, slim_bool vertical)
{
	slim_int space;
	slim_int unit;

	space = ElementStyle_ParseSize(str, len, &unit);
	if (space < 0)
		return;

	if (vertical) {
		if (unit == SLIM_STYLE_UNIT_PERCENT)
			return;
		ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_MARGIN_TOP, unit, space);
		ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, unit, space);
	} else {
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			ElementStyle_Init_AddFloat(style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, unit, SLIM_DECIMAL_FIXED_POINT(space, 1));
			ElementStyle_Init_AddFloat(style_init, SLIM_STYLE_NAME_MARGIN_LEFT, unit, SLIM_DECIMAL_FIXED_POINT(space, 1));
		} else {
			ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, unit, space);
			ElementStyle_Init_AddInteger(style_init, SLIM_STYLE_NAME_MARGIN_LEFT, unit, space);
		}
	}
}

static void
set_imgwidthheight(TElementStyleInitializer *style_init, slim_char *str, slim_int len, slim_bool width)
{
	slim_int size;
	slim_int unit;

	size = ElementStyle_ParseSize(str, len, &unit);
	if (size < 1)
		return;

	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		ElementStyle_Init_AddFloat(style_init,
			width ? SLIM_STYLE_NAME_WIDTH : SLIM_STYLE_NAME_HEIGHT,
			unit, SLIM_DECIMAL_FIXED_POINT(size, 1));
	} else {
		ElementStyle_Init_AddInteger(style_init,
			width ? SLIM_STYLE_NAME_WIDTH : SLIM_STYLE_NAME_HEIGHT,
			unit, size);
	}
}

static slim_bool
TWMLPageMaker_StyleImage(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_char *contstr;
	slim_offlen vspace, hspace, align, height, width, border;
	
	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);
	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_vspace, &vspace.off, &vspace.len ) ){
		set_imgvhspace(in_style_init, contstr + vspace.off, vspace.len, slim_true );
	}

	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_hspace, &hspace.off, &hspace.len ) ){
		set_imgvhspace(in_style_init, contstr + hspace.off, hspace.len, slim_false );
	}

	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_align, &align.off, &align.len ) ){
		if ( slim_ss_streq_ss(contstr + align.off, align.len,
				      SLIM_TKNAM_WMLVL_top, SLIM_TKLEN_WMLVL_top) ){
			ElementStyle_Init_AddEnumOrInteger(
				in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN,
				SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TOP, 0);
		}
		else if( slim_ss_streq_ss(contstr + align.off, align.len,
					   SLIM_TKNAM_WMLVL_bottom, SLIM_TKLEN_WMLVL_bottom) ){
			ElementStyle_Init_AddEnumOrInteger(
				in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN,
				SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BASELINE, 0);
		}
		else if( slim_ss_streq_ss(contstr + align.off, align.len,
					   SLIM_TKNAM_WMLVL_middle, SLIM_TKLEN_WMLVL_middle) ){
			ElementStyle_Init_AddEnumOrInteger(
				in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN,
				SLIM_FLAG_NONE, SLIM_STYLE_ENUM_MIDDLE, 0);
		}
	}
	
	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_width,
					&width.off, &width.len ) ){
		set_imgwidthheight(in_style_init, contstr + width.off, width.len, slim_true);
	}

	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_height,
					&height.off, &height.len ) ){
		set_imgwidthheight(in_style_init, contstr + height.off, height.len, slim_false);
	}

	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_border,
					&border.off, &border.len ) ){
		slim_int n = slim_www_ss_atoui(contstr + border.off, border.len, slim_nil, slim_nil);
		WMLPageMaker_AddStyleBorder(in_style_init, n, n, n, n);
	}

	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleP(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_char *contstr;
	slim_offlen align, mode;

	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);

	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, 10);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, 10);

	WMLPageMaker_AddStyleAlignLeft(in_style_init);
	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_align,
					&align.off, &align.len ) ){
		if( slim_ss_streq_ss(contstr + align.off, align.len,
			SLIM_TKNAM_WMLVL_left, SLIM_TKLEN_WMLVL_left) )
			WMLPageMaker_AddStyleAlignLeft(in_style_init); 
		else if(slim_ss_streq_ss(contstr + align.off, align.len,
			SLIM_TKNAM_WMLVL_center, SLIM_TKLEN_WMLVL_center) )
			WMLPageMaker_AddStyleAlignCenter(in_style_init); 
		else if(slim_ss_streq_ss(contstr + align.off, align.len,
			SLIM_TKNAM_WMLVL_right, SLIM_TKLEN_WMLVL_right) )
			WMLPageMaker_AddStyleAlignRight(in_style_init); 
	}

	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_mode,
					&mode.off, &mode.len ) ){
		if(slim_ss_streq_ss(contstr + mode.off, mode.len,
			SLIM_TKNAM_WMLVL_nowrap, SLIM_TKLEN_WMLVL_nowrap) )
			self->fCurrentPMode = SLIM_STYLE_ENUM_NOWRAP;
		else if(slim_ss_streq_ss(contstr + mode.off, mode.len,
			SLIM_TKNAM_WMLVL_wrap, SLIM_TKLEN_WMLVL_wrap) )
			self->fCurrentPMode = SLIM_STYLE_ENUM_NORMAL;
	}
	ElementStyle_Init_AddEnum(
		in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_FLAG_NONE, self->fCurrentPMode);

	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleTd(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_char *contstr;
	slim_int off = 0;
	slim_int padding = 2;
	slim_offlen bgcolor;

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_CELL);
	
#if 0
	/* Since Openwave does not display table border for WML contents,
	 * modification was made not to display border line of table.
	 * The following code was commented out.
	 */
	WMLPageMaker_AddStyleBorder(in_style_init, 1, 1, 1, 1);
#endif
	ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);

	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);

	/* Since Openwave supports this attribute */
	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_bgcolor, &bgcolor.off, &bgcolor.len ) ){
		TColor color = slim_www_read_html_color(contstr + bgcolor.off, bgcolor.len);
		if (color != SLIM_COLOR_TRANSPARENT)
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
	}
	
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_PADDING_TOP,
		SLIM_STYLE_UNIT_PX, padding);
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_PADDING_RIGHT,
		SLIM_STYLE_UNIT_PX, padding);
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_PADDING_BOTTOM,
		SLIM_STYLE_UNIT_PX, padding);
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_PADDING_LEFT,
		SLIM_STYLE_UNIT_PX, padding);

	if( !TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_align,
					 &off, slim_nil ) ){
		TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
		return slim_true;
	}

	switch( *(contstr + off) ){
	case SLIM_C('C'):
	case SLIM_C('c'):
		WMLPageMaker_AddStyleAlignCenter(in_style_init);
		break;
	case SLIM_C('R'):
	case SLIM_C('r'):
		WMLPageMaker_AddStyleAlignRight(in_style_init);
		break;
	case SLIM_C('L'):
	case SLIM_C('l'):
	case SLIM_C('D'):
	case SLIM_C('d'):
	default:
		WMLPageMaker_AddStyleAlignLeft(in_style_init);
		break;
	}
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleHr(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_int n, tlen;
	slim_char *t, *str, *contstr;
	slim_offlen val;
	slim_int height;

	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);
	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);
	ElementStyle_Init_AddFloat(
		in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, 0);
	ElementStyle_Init_AddColor(
		in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_FLAG_NONE, SLIM_WMLMAKER_STYLE_COLOR_BORDER);

	WMLPageMaker_AddStyleBorder(in_style_init, 1, 0, 0, 0);
	ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
		SLIM_DECIMAL_FIXED_POINT(1, 2));
	ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
		SLIM_DECIMAL_FIXED_POINT(1, 2));

	if(TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_size, &val.off, &val.len)){
		str = contstr + val.off;
		height = slim_ss_atoui(str, val.len, &t, &tlen) - 1;
		if (str != t && height > 0){
			ElementStyle_Init_AddInteger(
				in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, height);
		}
	}

	if(TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_width, &val.off, &val.len)){
		str = contstr + val.off;
		n = slim_ss_atoui(str, val.len, &t, &tlen);
		if (str != t && n > 0){
			if (tlen > 0 && *t == SLIM_C('%')){
				ElementStyle_Init_AddFloat(
					in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PERCENT,
					SLIM_DECIMAL_FIXED_POINT(n, 1));
			}else{
				ElementStyle_Init_AddInteger(
					in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
			}
		}
	}
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	return slim_true;
}

slim_bool
TWMLPageMaker_StyleAnchorX(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item,
						   TElementStyleInitializer *in_style_init, slim_bool in_valid)
{
	TEditorItem_Element *element;
	TPageEventTarget *evt;
	slim_int err;
	slim_pix style_pix;
	slim_bool valid = slim_false;

	if (in_item->uElement.fBase.fEditorElement) {
		/* dynamic style change */
		element = TPageEditor_LocateItem(self->fBase.fPageEditor, in_item->uElement.fBase.fEditorElement);
		if (element->fEventTarget) {
			evt = TPageDepot_LocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
			if (evt->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED))
				valid = slim_true;
			TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
		}
		TPageEditor_UnlocateItem(self->fBase.fPageEditor, in_item->uElement.fBase.fEditorElement);
	} else {
		valid = in_valid;
	}

	TWMLPageMaker_StyleInline(self, in_pix, in_item, in_style_init);
	if (valid) {
		err = TWMLPageMaker_LookUpCSSStyle(self, in_item, &style_pix);
		if (err == SLIM_E_NOMEM)
			return slim_false;
		if (err != SLIM_E_OK) {
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLUE);	/* Ugh!: */
			return slim_true;
		}
		TPageDepot_SetCSSStyle(TPageMaker_PageDepot(self), in_style_init, style_pix);
		if (!TPageDepot_IsInvalidCSSStyle(&self->fBase.fPane->fPageDepot, style_pix)) {
			TCSSDict_ReduceLookupEntry(&self->fBase.fPane->fPageDepot.fCSSParser.fDict, style_pix);
		}
	}
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleAnchor(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	return TWMLPageMaker_StyleAnchorX(self, in_pix, in_item, in_style_init, slim_false);
}

static slim_bool
TWMLPageMaker_StyleStrong(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	TWMLPageMaker_StyleBold(self, in_pix, in_item, in_style_init);
	return slim_true;
}

#define TWMLPageMaker_StyleEm TWMLPageMaker_StyleItalic

static slim_bool
TWMLPageMaker_StylePre(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_PRE);
	return slim_true;
}

#define SLIM_WMLPMAKER_TABLE_CELLSPACING_DEFAULT 1

static slim_bool
TWMLPageMaker_StyleTable(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_char *contstr;
	slim_offlen bgcolor;

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE);
	ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);

	WMLPageMaker_AddStyleAlignLeft(in_style_init);
	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);

#if 0
	/* Since Openwave does not display table border for WML contents,
	 * modification was made not to display border line of table.
	 * The following code was commented out.
	 */
	WMLPageMaker_AddStyleBorder(in_style_init, 1, 1, 1, 1);
#endif
	/* Since Openwave supports this attribute */
	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_bgcolor,
					&bgcolor.off, &bgcolor.len ) ){
		TColor color = slim_www_read_html_color(contstr + bgcolor.off, bgcolor.len);
		if (color != SLIM_COLOR_TRANSPARENT)
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
	}

	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));	

	ElementStyle_Init_AddIntegerPair(in_style_init, SLIM_STYLE_NAME_BORDER_SPACING, SLIM_FLAG_NONE,
		SLIM_WMLPMAKER_TABLE_CELLSPACING_DEFAULT, SLIM_WMLPMAKER_TABLE_CELLSPACING_DEFAULT, SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleTBody(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_ROW_GROUP);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleTRow(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_char *contstr;
	slim_offlen bgcolor;
	
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_ROW);
	ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);

	/* Since Openwave supports this attribute */
	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);
	if( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_bgcolor, &bgcolor.off, &bgcolor.len ) ){
		TColor color = slim_www_read_html_color(contstr + bgcolor.off, bgcolor.len);
		if (color != SLIM_COLOR_TRANSPARENT)
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
	}
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));

	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleFieldset(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	TWMLPageMaker_StyleBlock(self, in_pix, in_item, in_style_init);
	WMLPageMaker_AddStyleBorder(in_style_init, 1, 1, 1, 1); 
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_PADDING_TOP,
		SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(
		in_style_init, SLIM_STYLE_NAME_PADDING_LEFT,
		SLIM_STYLE_UNIT_PX, 1);

	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleRadioOpt(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	WMLPageMaker_AddStyleMargin(in_style_init, 2,2,2,2);
	TWMLPageMaker_StyleInline(self, in_pix, in_item, in_style_init);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleBig(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_X_LARGER, 0);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleSmall(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_X_SMALLER, 0);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleUnderline(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE, SLIM_STYLE_TEXTDECOR_UNDERLINE);
	return slim_true;
}

static slim_bool
TWMLPageMaker_StyleFont(TWMLPageMaker *self, slim_pix in_pix, TWMLBoxItem *in_item, TElementStyleInitializer *in_style_init)
{
	slim_char *contstr;
	slim_offlen color, size;
	
	contstr = TPageOutline_LockContentString(TPageMaker_PageOutline(self), 0);
	if ( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_color, &color.off, &color.len ) ) {
		TColor tcolor = slim_www_read_html_color(contstr + color.off, color.len);
		if (tcolor != SLIM_COLOR_TRANSPARENT) {
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, tcolor);
		}		
	}	
	if ( TWMLPageMaker_FindAttribute(self, &in_item->uElement, SLIM_TKID_WMLAT_size, &size.off, &size.len ) && size.len > 0) {
		slim_char * sizestr = contstr + size.off;
		slim_char *t;
		slim_int tlen, n;
		if (sizestr[0] == SLIM_C('-') || sizestr[0] == SLIM_C('+')){
			n = slim_www_ss_atoi(sizestr, size.len, &t, &tlen);
			if (sizestr != t)
				n = 3 + n;    /* 3 is a default base font size (HTML 4.01) */
		} else {
			n = slim_www_ss_atoui(sizestr, size.len, &t, &tlen);
		}
		if (sizestr != t) {
			if (n <= 0) {
				n = SLIM_FONT_SIZE_XXSMALL;
			} else {
				if (n >= 7)
					n = 7;
				n -= 8;
			}
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_PX, n);
		}
	}		

	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	return slim_true;
}

slim_bool
TWMLPageMaker_Default_InitStyle(TPageMaker *in_self, slim_pix in_pix, TOutlineItem *in_item,
								TElementStyleInitializer *in_style_init)
{
	TWMLPageMaker *self = (TWMLPageMaker *)in_self;
	TWMLBoxItem *item = (TWMLBoxItem *)in_item;
	slim_int id;

	if (in_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ROOT) {
		TWMLPageMaker_StyleRoot(self, in_pix, item, in_style_init);
		return slim_true;
	}
	if (in_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return slim_false;

	id = TOutlineItem_GetWMLElementInfo(in_item)->fBase.fID;

	switch (id) {
	case SLIM_TKID_WMLEL_br:
	case SLIM_TKID_WMLEL_input:
	case SLIM_TKID_WMLEL_select:
	case SLIM_TKID_WMLEL_CDSECT:
		return TWMLPageMaker_StyleInline(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_colgroup:
	case SLIM_TKID_WMLEL_radiosel:
		return TWMLPageMaker_StyleBlock(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_a:
	case SLIM_TKID_WMLEL_anchor:
		return TWMLPageMaker_StyleAnchor(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_p:
		return TWMLPageMaker_StyleP(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_pre:
		return TWMLPageMaker_StylePre(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_img:
		return TWMLPageMaker_StyleImage(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_big:
		return TWMLPageMaker_StyleBig(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_small:
		return TWMLPageMaker_StyleSmall(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_b:
		return TWMLPageMaker_StyleBold(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_i:
		return TWMLPageMaker_StyleItalic(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_u:
		return TWMLPageMaker_StyleUnderline(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_em:
		return TWMLPageMaker_StyleEm(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_strong:
		return TWMLPageMaker_StyleStrong(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_hr:
		return TWMLPageMaker_StyleHr(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_fieldset:
		return TWMLPageMaker_StyleFieldset(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_table:
		return TWMLPageMaker_StyleTable(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_tbody:
		return TWMLPageMaker_StyleTBody(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_tr:
		return TWMLPageMaker_StyleTRow(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_td:
		return TWMLPageMaker_StyleTd(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_wml:
		return TWMLPageMaker_StyleWML(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_card:
		return TWMLPageMaker_StyleCard(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_radioopt:
		return TWMLPageMaker_StyleRadioOpt(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_caption:
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_CENTER);
		return TWMLPageMaker_StyleBlock(self, in_pix, item, in_style_init);
	case SLIM_TKID_WMLEL_font:
		return TWMLPageMaker_StyleFont(self, in_pix, item, in_style_init);
	default:
		return TWMLPageMaker_StyleNone(self, in_pix, item, in_style_init);
	}
}

slim_bool
TWMLPageMaker_PrepareElementStyle(TWMLPageMaker *self, slim_pix pix, TWMLBoxItem *item, TElementStyle *out_style)
{
	TElementStyleClass *style_class;
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_bool ret;

	style_class = &self->fBase.fPane->fPageDepot.fElementStyleClass;
	TElementStyle_Initialize(&empty_style, style_class);
	TElementStyle_Initialize(out_style, style_class);

	if (!ElementStyle_StartInit(&style_init, style_class, out_style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
		return slim_false;

	ret = (*self->fBase.fClass->fInitStyleProc)((TPageMaker *)self, pix, (TOutlineItem *)item, &style_init);

	ElementStyle_EndInit(&style_init);
	TElementStyle_Tidy(&empty_style, style_class);

	return ret;
}

/* Pana compatible style */
slim_bool
TWMLPageMaker_PanaCompatible_InitStyle(TPageMaker *self, slim_pix in_pix, TOutlineItem *in_item,
									   TElementStyleInitializer *in_style_init)
{
	if (in_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
		switch (TOutlineItem_GetWMLElementInfo(in_item)->fBase.fID) {
		case SLIM_TKID_WMLEL_em:
		case SLIM_TKID_WMLEL_i:
			ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE, SLIM_STYLE_TEXTDECOR_BLINK);
			return slim_true;
		case SLIM_TKID_WMLEL_strong:
		case SLIM_TKID_WMLEL_b:
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
			ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_WHITE);
			return slim_true;
		default:
			break;
		}
	}

	return TWMLPageMaker_Default_InitStyle(self, in_pix, in_item, in_style_init);
}

#endif /* SLIM_CONFIG_USE_WML */
