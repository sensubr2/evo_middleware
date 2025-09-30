/*
	slim_pmaker_html_style.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>
#include <slim/private/token/csssc.h>

#define THTMLPageMaker_FontSizeNameToValue(self, name) (THTMLPageMaker_AWSIF((self))->fFontDatabase->fFontSizeNameToValue[-(name)])

/* <table frame = ... > */
static void
HTMLPageMaker_DefStyle_SetTabelFrames(TElementStyleInitializer *in_style_init,
	slim_int in_top, slim_int in_right, slim_int in_bottom, slim_int in_left)
{
	if (!in_top) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, 0);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	}
	if (!in_right) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_UNIT_PX, 0);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	}
	if (!in_bottom) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX, 0);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	}
	if (!in_left) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, SLIM_STYLE_UNIT_PX, 0);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	}
}

static void
HTMLPageMaker_DefStyle_SetBorders(TElementStyleInitializer *in_style_init,
	slim_int in_border_style, slim_int in_top, slim_int in_right, slim_int in_bottom, slim_int in_left)
{
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, in_top);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_UNIT_PX, in_right);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX, in_bottom);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, SLIM_STYLE_UNIT_PX, in_left);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE, in_border_style);
}

#define SLIM_HTML_STYLE_3DBORDERCOLOR SLIM_COLOR_LIGHTGRAY
static void
HTMLPageMaker_DefStyle_Set3DBorders(TElementStyleInitializer *in_style_init,
	slim_int in_border_style, slim_int in_top, slim_int in_right, slim_int in_bottom, slim_int in_left)
{
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, in_top);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_UNIT_PX, in_right);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX, in_bottom);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, SLIM_STYLE_UNIT_PX, in_left);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE, in_border_style);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_3DBORDERCOLOR);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_3DBORDERCOLOR);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_3DBORDERCOLOR);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_3DBORDERCOLOR);
}

static void
THTMLPageMaker_Style_DirAttr(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init, slim_int in_id)
{
#ifdef SLIM_CONFIG_USE_RTL
	slim_char *str;
	slim_int len;
	slim_int unicode_bidi;
	TOutlineNameID *id;
	TOutlineAttributesReader reader;

	switch (in_id) {
	case SLIM_TKID_HTEL_applet:
	case SLIM_TKID_HTEL_base:
	case SLIM_TKID_HTEL_basefont:
	case SLIM_TKID_HTEL_bgsound:
	case SLIM_TKID_HTEL_br:
	case SLIM_TKID_HTEL__x_caption:
	case SLIM_TKID_HTEL_embed:
	case SLIM_TKID_HTEL__end_form:
	case SLIM_TKID_HTEL_frame:
	case SLIM_TKID_HTEL_frameset:
	case SLIM_TKID_HTEL_iframe:
	case SLIM_TKID_HTEL_param:
	case SLIM_TKID_HTEL_script:
	case SLIM_TKID_HTEL__x_td:
	case SLIM_TKID_HTEL__x_tr:
		return;
	case SLIM_TKID_HTEL_bdo:
		unicode_bidi = SLIM_STYLE_ENUM_BIDI_OVERRIDE;
		break;
	default:
		unicode_bidi = SLIM_STYLE_ENUM_EMBED;
		break;
	}

	TOutlineAttributesReader_Start(&reader, TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &str, &len)) {
		switch (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID) {
		case SLIM_TKID_HTAT_dir:
			if (slim_ss_istreq_ss(str, len, SLIM_T("rtl"), 3)) {
				ElementStyle_Init_AddEnum(
					in_style_init, SLIM_STYLE_NAME_DIRECTION, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_RTL);
				ElementStyle_Init_AddEnum(
					in_style_init, SLIM_STYLE_NAME_UNICODE_BIDI, SLIM_FLAG_NONE, unicode_bidi);
			} else if (slim_ss_istreq_ss(str, len, SLIM_T("ltr"), 3)) {
				ElementStyle_Init_AddEnum(
					in_style_init, SLIM_STYLE_NAME_DIRECTION, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_LTR);
				ElementStyle_Init_AddEnum(
					in_style_init, SLIM_STYLE_NAME_UNICODE_BIDI, SLIM_FLAG_NONE, unicode_bidi);
			}
			break;
		default:
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
#endif
}

static void
THTMLPageMaker_DefStyle_Block(THTMLPageMaker *self, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
}

static void
THTMLPageMaker_DefStyle_Inline(THTMLPageMaker *self, TElementStyleInitializer *in_style_init)
{
}

static void
THTMLPageMaker_DefStyle_NeverDisplayed(THTMLPageMaker *self, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_NONE);
}

static void
THTMLPageMaker_DefStyle_PRE(THTMLPageMaker *self, TElementStyleInitializer *in_style_init)
{
	TFixedString fs;
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_PRE);
	denom = THTMLPageMaker_StylePref(self).fPreVertMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			THTMLPageMaker_StylePref(self).fPreVertMarginUnit,
			THTMLPageMaker_StylePref(self).fPreTopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			THTMLPageMaker_StylePref(self).fPreVertMarginUnit,
			THTMLPageMaker_StylePref(self).fPreBottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			THTMLPageMaker_StylePref(self).fPreVertMarginUnit,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fPreTopMargin, denom));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			THTMLPageMaker_StylePref(self).fPreVertMarginUnit,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fPreBottomMargin, denom));
	}

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fPreVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fPreVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fPreVertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fPreVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fPreVertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fPreVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fPreVertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fPreVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fPreVertMargin, denom));
		}
	}

	fs = TPageDepot_NewFixedString(THTMLPageMaker_PageDepot(self), SLIM_T("monospace"), 9);
	if (fs){
		/* Ugh!: handle memerr */
		ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
			SLIM_STYLE_ENUM_ANON, fs);
	}
}

static void
THTMLPageMaker_DefStyle_S(THTMLPageMaker *self, TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE,
		SLIM_STYLE_TEXTDECOR_LINETHROUGH);
}

static TColor
THTMLPageMaker_SystemColor(THTMLPageMaker *self, slim_char *in_s, slim_int in_len)
{
	TCSSSysColorInfo *syscol_id;
	TColor *table;

	syscol_id = CSSSysColorInfo_FindSS(in_s, in_len);
	SLIM_ASSERT(syscol_id);
	table = THTMLPageMaker_PageDepot(self)->fClass->fCSSParserClass.fSystemColorTable;
	if (table)
		return table[syscol_id->fBase.fID];
	else
		return syscol_id->fColor;
}

slim_bool
THTMLPageMaker_Style_AnchorX(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box,
							 TElementStyleInitializer *in_style_init, slim_bool in_valid)
{
	TEditorItem_Element *element;
	TPageEventTarget *evt;
	slim_bool valid;

	valid = in_valid;
	if (!valid && in_box->uElement.fBase.fEditorElement) {
		/* dynamic style change */
		element = TPageEditor_LocateItem(self->fBase.fPageEditor, in_box->uElement.fBase.fEditorElement);
		if (element->fEventTarget) {
			evt = TPageDepot_LocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
			if (evt->fEventTargetFlag & (SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED))
				valid = slim_true;
			TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
		}
		TPageEditor_UnlocateItem(self->fBase.fPageEditor, in_box->uElement.fBase.fEditorElement);
	}

	THTMLPageMaker_DefStyle_Inline(self, in_style_init);
	if (valid)
		THTMLPageMaker_SetCSSStyleX(self, in_style_init, in_box->uElement.fStyle, -1);

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_A(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return THTMLPageMaker_Style_AnchorX(self, in_box_pix, in_box, in_style_init, slim_false);
}

slim_bool
THTMLPageMaker_Style_ABBR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/* Ugh!: */
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_ACRONYM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/* Ugh!: */
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_ADDRESS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_APPLET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_APPLET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_AREA(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_ARTICLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_ASIDE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_AUDIO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_AUDIO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
						   TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen;
	slim_bool found;

	found = slim_false;
	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_controls:
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INLINE);
			found = slim_true;
			break;
		default:
			break;
		}
		if (found) {
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_B(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BASE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_BASEFONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TOutlineAttributesReader reader;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_size:
			if (s && slen > 0){
				n = slim_www_ss_atoui(s, slen, &t, &tlen);
				if (s != t){
					if (n <= 0)
						n = 1;
					else if (n > 7)
						n = 7;
					state->fBasefontSize = n;
				}
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BDO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BGSOUND(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BIG(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_X_LARGER, 0);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BLINK(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE, SLIM_STYLE_TEXTDECOR_BLINK);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BLOCKQUOTE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMakerStylePref *style_pref;
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);

	style_pref = &THTMLPageMaker_StylePref(self);
	denom = style_pref->fBlockquoteTopMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			style_pref->fBlockquoteTopMarginUnit, style_pref->fBlockquoteTopMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			style_pref->fBlockquoteTopMarginUnit, SLIM_DECIMAL_FIXED_POINT(style_pref->fBlockquoteTopMargin, denom));
	}
	denom = style_pref->fBlockquoteRightMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT,
			style_pref->fBlockquoteRightMarginUnit, style_pref->fBlockquoteRightMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT,
			style_pref->fBlockquoteRightMarginUnit, SLIM_DECIMAL_FIXED_POINT(style_pref->fBlockquoteRightMargin, denom));
	}
	denom = THTMLPageMaker_StylePref(self).fBlockquoteBottomMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			style_pref->fBlockquoteBottomMarginUnit, style_pref->fBlockquoteBottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			style_pref->fBlockquoteBottomMarginUnit, SLIM_DECIMAL_FIXED_POINT(style_pref->fBlockquoteBottomMargin, denom));
	}
	denom = THTMLPageMaker_StylePref(self).fBlockquoteLeftMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT,
			style_pref->fBlockquoteLeftMarginUnit, style_pref->fBlockquoteLeftMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT,
			style_pref->fBlockquoteLeftMarginUnit, SLIM_DECIMAL_FIXED_POINT(style_pref->fBlockquoteLeftMargin, denom));
	}

	if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fBlockquoteLeftMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteLeftMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteLeftMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteLeftMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fBlockquoteLeftMargin, denom));
		}
		denom = THTMLPageMaker_CompactStylePref(self).fBlockquoteRightMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteRightMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteRightMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteRightMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fBlockquoteRightMargin, denom));
		}
	}
	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fBlockquoteVertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_StylePrepare_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, spec, spec_pseudo;

	/* for add CSS rule */
	TPageDepot *depot;
	TCSSRulePrecSelInfo info;
	TStyleTuple style;
	TColor color, lcolor, vcolor, acolor;
	slim_bool link, vlink, alink;

	SLIM_STRUCT_UNINITIALIZE(lcolor);
	SLIM_STRUCT_UNINITIALIZE(vcolor);
	SLIM_STRUCT_UNINITIALIZE(acolor);

	depot = THTMLPageMaker_PageDepot(self);
	TCSSRulePrecSelInfo_Tidy(&info);
	info.fNextPrecSelInfo = slim_pix_nil;
	style.uScalar.fType = SLIM_STYLE_TUPLE_COLOR;
	style.uScalar.fFlag = SLIM_STYLE_COLOR_HEX;
	style.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;

	spec = SLIM_CSS_SPECIFICITY_NONE;
	CSSParser_SetTypeSpecificity(&spec, SLIM_CSS_STYLE_TYPE_AUTHOR);

	if (state->fBasefontColor != SLIM_COLOR_TRANSPARENT) {
		style.uScalar.u.Color = state->fBasefontColor;
		style.uScalar.fName = SLIM_STYLE_NAME_COLOR;
		info.fType = SLIM_CSS_PRECSEL_NONE;
		TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_body->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
	}

	spec_pseudo = spec;
	/* in CSS2 specification,
	   6.4.4 Precedence of non-CSS presentational hints

	   The UA may choose to honor presentational hints from other
	   sources than style sheets, for example the FONT element or the
	   "align" attribute in HTML. If so, the non-CSS presentational
	   hints must be translated to the corresponding CSS rules with
	   specificity equal to zero. The rules are assumed to be at the
	   start of the author style sheet and may be overridden by
	   subsequent style sheet rules.

	   However, if pseudo style is speficied, it may override other 0 specificity rule
	   (such as {color:red}) and no effect.
	   Browser for embeded system should put strong emphasis on especially focus style.
	*/
	CSSParser_IncSpecificity(&spec_pseudo, 0, 1, 0);
	
	link = vlink = alink = slim_false;
	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_link:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				link = slim_true;
				lcolor = color;
			}
			break;
		case SLIM_TKID_HTAT_vlink:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				vlink = slim_true;
				vcolor = color;
			}
			break;
		case SLIM_TKID_HTAT_alink:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				alink = slim_true;
				acolor = color;
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	/*
	  6.4.4 Precedence of non-CSS presentational hints The UA
	  may choose to honor presentational hints from other sources than style
	  sheets, for example the FONT element or the "align" attribute in
	  HTML. If so, the non-CSS presentational hints must be translated to
	  the corresponding CSS rules with specificity equal to zero (= 0). The rules
	  are assumed to be at the start of the author style sheet and may be
	  overridden by subsequent style sheet rules.
	*/
	style.uScalar.fName = SLIM_STYLE_NAME_COLOR;
	info.fType = SLIM_CSS_PRECSEL_PSEUDO;
	if (link){
		style.uScalar.u.Color = lcolor;
		info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_link;
		TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
	}
	if (vlink){
		style.uScalar.u.Color = vcolor;
		info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_visited;
		TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec);
	}
	if (alink){
		style.uScalar.u.Color = acolor;
		info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_active;
		TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec_pseudo);
		info.fVal.fPseudo.fPseudoId = SLIM_TOKEN_CSSPD_focus;
		TCSSParser_AddRule(&depot->fCSSParser, &SLIM_TOKEN_HTEL_a->fBase, &info, SLIM_TOKEN_CSSP_color, &style, spec_pseudo);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int slen, err, n, tlen, scrolling, overflow;
	TURLString url;
	TColor color;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_text:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_background:
			if (slen <= 0)
				break;
			err = TPageDepot_NewURLString(THTMLPageMaker_PageDepot(self), TNetDoc_BaseURL(self->fBase.fNetDoc),
				s, slen, &url);
			if (err == SLIM_E_OK){
				ElementStyle_Init_AddEnumOrURL(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, SLIM_FLAG_NONE,
					SLIM_STYLE_ENUM_ANON, url);
			} else if (err == SLIM_E_NOMEM) 
				goto memory_error;
			break;
		case SLIM_TKID_HTAT_bgproperties:
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("fixed")))
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT, SLIM_FLAG_NONE,
										  SLIM_STYLE_ENUM_FIXED);
			break;
		case SLIM_TKID_HTAT_scroll:
			scrolling = slim_www_read_html_scrolling(s, slen);
			switch (scrolling) {
			case SLIM_LAYOUT_SCROLLING_YES:
				overflow = SLIM_STYLE_ENUM_SCROLL;
				break;
			case SLIM_LAYOUT_SCROLLING_NO:
				overflow = SLIM_STYLE_ENUM_HIDDEN;
				break;
			default:
				overflow = SLIM_STYLE_ENUM_AUTO;
				break;
			}
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_X, SLIM_FLAG_NONE, overflow);
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_Y, SLIM_FLAG_NONE, overflow);
			break;

		/* attributes below behave in very queer manner in the existing browsers such as Redmond one */
		/* make them obsolete as deprecated attributes */
		/* mmm..., a populer web page design software generates <body lm=0 tm=0 rm=0 bm=0 mw=0 mh=0> to
		 * set body margins to zero...; there is no alternative to do that...(;_;) */
		case SLIM_TKID_HTAT_topmargin:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_rightmargin:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_bottommargin:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_leftmargin:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, n);
			break;

		}
	}
	TOutlineAttributesReader_End( &reader);

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_marginwidth:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t) {
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, n);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, n);
			}
			break;
		case SLIM_TKID_HTAT_marginheight:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t) {
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, n);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, n);
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
memory_error:
	TOutlineAttributesReader_End( &reader);
	return slim_false;

}

slim_bool
THTMLPageMaker_Style_BODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int margin_width, margin_height, denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_PageLayout(self)->fReqMarginWidth != -1)
		margin_width = THTMLPageMaker_PageLayout(self)->fReqMarginWidth;
	else
		margin_width = TBrowserPane_CanvasMarginWidth(TPageMaker_Pane(&self->fBase));
	if (THTMLPageMaker_PageLayout(self)->fReqMarginHeight != -1)
		margin_height = THTMLPageMaker_PageLayout(self)->fReqMarginHeight;
	else
		margin_height = TBrowserPane_CanvasMarginHeight(TPageMaker_Pane(&self->fBase));
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, margin_height);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, margin_width);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, margin_height);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, margin_width);

	if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin, denom));
		}
	}
	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Inline(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_BR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	slim_char *s;
	slim_int slen, clear;

	TOutlineAttributesReader_Start(&reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID) {
		case SLIM_TKID_HTAT_clear:
			clear = slim_www_read_clear(s, slen);
			if (clear != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_CLEAR, SLIM_FLAG_NONE, clear);
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_BUTTON(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TEditorItem_Element *element;
	TPageEventTarget *evt;
	slim_int style = SLIM_STYLE_ENUM_OUTSET;

	if (in_box->uElement.fBase.fEditorElement) {
		element = TPageEditor_LocateItem(self->fBase.fPageEditor, in_box->uElement.fBase.fEditorElement);
		if (element->fEventTarget) {
			evt = TPageDepot_LocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
			if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_BUTTON_PUSHED)
				style = SLIM_STYLE_ENUM_INSET;
			TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
		}
		TPageEditor_UnlocateItem(self->fBase.fPageEditor, in_box->uElement.fBase.fEditorElement);
	}

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INLINE_BLOCK);
	HTMLPageMaker_DefStyle_Set3DBorders(in_style_init, style, 2, 2, 2, 2);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX,
		THTMLPageMaker_SystemColor(self, SLIM_T("ButtonFace"), 10));
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_TOP, SLIM_STYLE_UNIT_PX, 2);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_BOTTOM, SLIM_STYLE_UNIT_PX, 2);
	ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_PADDING_RIGHT,
		SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(1, 1));
	ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_PADDING_LEFT,
		SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(1, 1));
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_CENTER);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, SLIM_FONT_SIZE_SMALL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_400);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_VARIANT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
#if 0
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STRETCH, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnumOrFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE_ADJUST, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_NONE, 0);
#endif
	ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, slim_nil);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_X, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_HIDDEN);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_Y, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_HIDDEN);

	if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self))) {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_PADDING_LEFT,
			SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(1, 2));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT,
			SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(1, 2));
	}
	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_PADDING_TOP,
			SLIM_STYLE_UNIT_PX, 2);
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_PADDING_BOTTOM,
			SLIM_STYLE_UNIT_PX, 2);
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_BUTTON(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	TColor color;
	slim_char *s;
	slim_int slen;
	slim_bool disabled;

	disabled = slim_false;
	TOutlineAttributesReader_Start(&reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		if (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID == SLIM_TKID_HTAT_disabled) {
			disabled = slim_true;
			break;
		}
	}
	TOutlineAttributesReader_End(&reader);
	
	if (disabled)
		color = THTMLPageMaker_SystemColor(self, SLIM_T("GrayText"), 8);
	else
		color = THTMLPageMaker_SystemColor(self, SLIM_T("ButtonText"), 10);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, color);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_CANVAS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n;
	slim_bool percent;

	if (!TBrowserPane_EnableCanvasElement(self->fBase.fPane)) {
		return slim_true;
	}

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (!percent && n != 0) {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (!percent && n != 0) {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	return slim_true;
#else
	return slim_true;
#endif /* SLIM_CONFIG_USE_CANVAS */
}

slim_bool
THTMLPageMaker_AttrStyle_CAPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, caption_side, text_align;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			caption_side = SLIM_STYLE_ENUM_ANON;
			text_align = SLIM_STYLE_ENUM_ANON;
			caption_side = slim_www_read_valign(s, slen);
			if(!(caption_side == SLIM_STYLE_ENUM_TOP || caption_side == SLIM_STYLE_ENUM_BOTTOM)){
				if(caption_side == SLIM_STYLE_ENUM_MIDDLE)
					text_align = SLIM_STYLE_ENUM_CENTER;
				else
					text_align = slim_www_read_align(s, slen);
				caption_side = SLIM_STYLE_ENUM_ANON;
			}
				 
			if (caption_side != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_CAPTION_SIDE, SLIM_FLAG_NONE, caption_side);
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;

}

slim_bool
THTMLPageMaker_Style_CAPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_CAPTION);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_CENTER);

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_ImplicitCaption(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_TABLE_CAPTION);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_LEFT);

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_CENTER(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_X_CENTER);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_CITE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_CODE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TFixedString fs;

	fs = TPageDepot_NewFixedString(THTMLPageMaker_PageDepot(self), SLIM_T("monospace"), 9);
	if (fs == slim_nil)
		return slim_false;
	ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, fs);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_COL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, valign, align;
	slim_pix tcols_pix;
	THTMLBox_Element *tcols;
	TColor color;
	slim_bool percent, width = slim_false;

	/* col's attributes */
	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_true, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			width = slim_true;
			break;
		case SLIM_TKID_HTAT_align:
			align = slim_www_read_x_align(s, slen);
			if(align != SLIM_STYLE_ENUM_ANON){
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, align);
			}
			break;
		case SLIM_TKID_HTAT_valign:
			valign = slim_www_read_valign(s, slen);
			switch(valign){
			case SLIM_STYLE_ENUM_TOP:
			case SLIM_STYLE_ENUM_MIDDLE:
			case SLIM_STYLE_ENUM_BOTTOM:
			case SLIM_STYLE_ENUM_BASELINE:
				break;
			default:
				valign = SLIM_STYLE_ENUM_ANON;
				break;
			}
			if (valign != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
					valign, 0);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	/* colsgroup's attributes */
	if (!width) {
		tcols_pix = THTMLPageMaker_ParentItem(self, in_box_pix);
		tcols = THTMLPageMaker_LockItem(self, tcols_pix);
		if(TOutlineItem_GetHTMLElementInfo((TOutlineItem *)tcols) == SLIM_TOKEN_HTEL_colgroup){
			TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), tcols->fBase.fAttrPix);
			while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
				switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
				case SLIM_TKID_HTAT_width:
					if (slim_www_read_width_height(s, slen, slim_true, &n, &percent)) {
						if (percent) {
							ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
								SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
						} else {
							ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
						}
					}
					break;
				}
			}
			TOutlineAttributesReader_End( &reader);
		}
		THTMLPageMaker_UnlockItem(self, tcols_pix);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_COL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_COLUMN);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, 0);
	ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);

	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_COLGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, valign;
	TColor color;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_true, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_valign:
			valign = slim_www_read_valign(s, slen);
			switch(valign){
			case SLIM_STYLE_ENUM_TOP:
			case SLIM_STYLE_ENUM_MIDDLE:
			case SLIM_STYLE_ENUM_BOTTOM:
			case SLIM_STYLE_ENUM_BASELINE:
				break;
			default:
				valign = SLIM_STYLE_ENUM_ANON;
				break;
			}
			if (valign != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
					valign, 0);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_COLGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_COLUMN_GROUP);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_DATALIST(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
						  TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_DD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_DEL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/* Ugh!: block? */
	ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE, SLIM_STYLE_TEXTDECOR_LINETHROUGH);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_DFN(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_DIV(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}


slim_bool
THTMLPageMaker_AttrStyle_DIV(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, text_align;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			text_align = slim_www_read_x_align(s, slen);
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}


slim_bool
THTMLPageMaker_Style_DL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	denom = THTMLPageMaker_StylePref(self).fListVertMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			THTMLPageMaker_StylePref(self).fListVertMarginUnit,
			THTMLPageMaker_StylePref(self).fListTopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			THTMLPageMaker_StylePref(self).fListVertMarginUnit,
			THTMLPageMaker_StylePref(self).fListBottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			THTMLPageMaker_StylePref(self).fListVertMarginUnit,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fListTopMargin, denom));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			THTMLPageMaker_StylePref(self).fListVertMarginUnit,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fListBottomMargin, denom));
	}

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fListVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fListVertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fListVertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fListVertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fListVertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_DT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_EM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_EMBED(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_EMBED(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_hspace:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT,
					SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT,
					SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_vspace:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
					SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
					SLIM_STYLE_UNIT_PX, n);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FIELDSET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	HTMLPageMaker_DefStyle_Set3DBorders(in_style_init, SLIM_STYLE_ENUM_INSET, 1, 1, 1, 1);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FIGCAPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FIGURE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_FONT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	THTMLPageMakerProgressState *state = self->fCurrentState;
	TOutlineAttributesReader reader;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;
	TColor color;
	TFixedString fs;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_color:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, color);
				if (THTMLPageMaker_QuirksMode(self)) {
					ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_X_LINE_COLOR, SLIM_STYLE_COLOR_HEX, color);
				}
			}
			break;
		case SLIM_TKID_HTAT_size:
			if (s && slen > 0){
				if (s[0] == SLIM_C('-') || s[0] == SLIM_C('+')){
					n = slim_www_ss_atoi(s, slen, &t, &tlen);
					if (s != t)
						n = state->fBasefontSize + n;
				}else{
					n = slim_www_ss_atoui(s, slen, &t, &tlen);
				}
				if (s != t){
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
			break;
		case SLIM_TKID_HTAT_face:
			if (s && slen > 0) {
				fs = TPageDepot_NewFixedString(THTMLPageMaker_PageDepot(self), s, slen);
				if (fs == slim_nil) {
					TOutlineAttributesReader_End( &reader);
					return slim_false;
				}
				ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
					SLIM_STYLE_ENUM_ANON, fs);
			}
			break;
		default:
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FOOTER(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FORM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style__END_FORM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FRAME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	if (TBrowserPane_EnablePseudoFrame(TPageMaker_Pane(self))) {
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_TOP);
		ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_INHERIT, 0);
		ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_INHERIT, 0);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_FRAMESET(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	if (TBrowserPane_EnablePseudoFrame(TPageMaker_Pane(self))) {
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_TABLE);
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
			SLIM_STYLE_READONLY|SLIM_STYLE_UNIT_PERCENT, SLIM_DECIMAL_FIXED_POINT(100, 1));
	} else {
		THTMLPageMaker_DefStyle_NeverDisplayed(self, in_style_init);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_Hx(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return THTMLPageMaker_AttrStyle_DIV(self, in_box_pix, in_box, in_style_init);
}

slim_bool
THTMLPageMaker_Style_H1(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_FONT_SIZE_XXLARGE);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH1TopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH1BottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XXLARGE),
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH1TopMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XXLARGE)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH1BottomMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XXLARGE)));
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fH1VertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH1VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH1VertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH1VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH1VertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH1VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH1VertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH1VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH1VertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_H2(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_FONT_SIZE_XLARGE);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH2TopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH2BottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XLARGE),
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH2TopMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XLARGE)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH2BottomMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XLARGE)));
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fH2VertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH2VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH2VertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH2VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH2VertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH2VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH2VertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH2VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH2VertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_H3(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_FONT_SIZE_LARGE);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH3TopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH3BottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_LARGE),
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH3TopMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_LARGE)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH3BottomMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_LARGE)));
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fH3VertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH3VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH3VertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH3VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH3VertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH3VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH3VertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH3VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH3VertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_H4(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_FONT_SIZE_MEDIUM);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH4TopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH4BottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(1, 1));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH4TopMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH4BottomMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fH4VertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH4VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH4VertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH4VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH4VertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH4VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH4VertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH4VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH4VertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_H5(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_FONT_SIZE_SMALL);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH5TopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH5BottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_SMALL),
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH5TopMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_SMALL)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH5BottomMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_SMALL)));
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fH5VertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH5VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH5VertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH5VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH5VertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH5VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH5VertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH5VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH5VertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_H6(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, SLIM_FONT_SIZE_XSMALL);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH6TopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX,
								   THTMLPageMaker_StylePref(self).fH6BottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XSMALL),
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_MEDIUM)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH6TopMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XSMALL)));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fH6BottomMargin,
									 THTMLPageMaker_FontSizeNameToValue(self, SLIM_FONT_SIZE_XSMALL)));
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fH6VertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH6VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH6VertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH6VertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fH6VertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fH6VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH6VertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fH6VertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fH6VertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_HEAD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_NeverDisplayed(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_HEADER(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_HGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

/* HR */

slim_bool
THTMLPageMaker_AttrStyle_HR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, align = SLIM_STYLE_ENUM_ANON;
	TOutlineAttributesReader reader;
	TColor color;
	slim_bool percent, noshade = slim_false;

	color = SLIM_HTML_STYLE_3DBORDERCOLOR;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			align = slim_www_read_align(s, slen);
			if (align == SLIM_STYLE_ENUM_LEFT){
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_FLAG_NONE,
												   SLIM_STYLE_ENUM_AUTO, 0);
			}else if (align == SLIM_STYLE_ENUM_RIGHT){
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_FLAG_NONE,
												   SLIM_STYLE_ENUM_AUTO, 0);
			}else{
				align = SLIM_STYLE_ENUM_ANON;
			}
			break;
		case SLIM_TKID_HTAT_noshade:
			noshade = slim_true;
			break;
		case SLIM_TKID_HTAT_size:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_color:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				noshade = slim_true; /* only color attribute fills up the HR */
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	/* center or unknown value is specified, or value is not specified -> center */
	if (align == SLIM_STYLE_ENUM_ANON) {
		ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_FLAG_NONE,
										   SLIM_STYLE_ENUM_AUTO, 0);
		ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_FLAG_NONE,
										   SLIM_STYLE_ENUM_AUTO, 0);
	}
	if (noshade) {
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, color);
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, color);
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, color);
		ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, color);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE,
				SLIM_STYLE_ENUM_SOLID);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE,
				SLIM_STYLE_ENUM_SOLID);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE,
				SLIM_STYLE_ENUM_SOLID);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE,
				SLIM_STYLE_ENUM_SOLID);
	}
		
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_HR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/* default styles */
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, 0);
	HTMLPageMaker_DefStyle_Set3DBorders(in_style_init, SLIM_STYLE_ENUM_INSET, 1, 1, 1, 1);
	ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_EM,
		SLIM_DECIMAL_FIXED_POINT(1, 2));
	ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_EM,
		SLIM_DECIMAL_FIXED_POINT(1, 2));
	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
			SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(1, 2));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
			SLIM_STYLE_UNIT_EM, SLIM_DECIMAL_FIXED_POINT(1, 2));
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_HTML(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_BLOCK);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_I(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_IFRAME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, align;
	slim_int float_type = SLIM_STYLE_ENUM_ANON;
	slim_bool frame_border = slim_true;	/* default : draw border  */
	slim_bool flottante = slim_false;	/* default : is not float */
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_frameborder:
			frame_border = slim_www_read_html_yesno01(s, slen);
			break;
		case SLIM_TKID_HTAT_align:
			align = slim_www_read_align(s, slen);
			if(align == SLIM_STYLE_ENUM_LEFT || align == SLIM_STYLE_ENUM_RIGHT){
				flottante = slim_true;
				float_type = align;
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FLOAT, SLIM_FLAG_NONE, align);
			}else{
				if(align == SLIM_STYLE_ENUM_CENTER)
					align = SLIM_STYLE_ENUM_MIDDLE;
				else{
					align = slim_www_read_valign(s, slen);
					if(align == SLIM_STYLE_ENUM_BOTTOM)
						align = SLIM_STYLE_ENUM_BASELINE;
				}
				if(align != SLIM_STYLE_ENUM_ANON){
					ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE, align, 0);
				}
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	if (frame_border)
		HTMLPageMaker_DefStyle_Set3DBorders(in_style_init, SLIM_STYLE_ENUM_INSET, 1, 1, 1, 1);

	if (flottante) {
		if (float_type == SLIM_STYLE_ENUM_LEFT)
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, 3);
		else
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, 3);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_IFRAME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_IMG(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, align, e;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_align:
			align = slim_www_read_align(s, slen);
			if(align == SLIM_STYLE_ENUM_LEFT || align == SLIM_STYLE_ENUM_RIGHT){
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FLOAT, SLIM_FLAG_NONE, align);
				if(THTMLPageMaker_QuirksMode(self)){
					if(align == SLIM_STYLE_ENUM_LEFT)
						e = SLIM_STYLE_NAME_MARGIN_RIGHT;
					else
						e = SLIM_STYLE_NAME_MARGIN_LEFT;
					ElementStyle_Init_AddInteger(in_style_init, e, SLIM_STYLE_UNIT_PX, 3 /* Ugh!: config */);
				}
			}else{
				if(align == SLIM_STYLE_ENUM_CENTER) /* "center" is not in the specificatin, but both IE and NN support that... */
					align = SLIM_STYLE_ENUM_MIDDLE;
				else{
					align = slim_www_read_valign(s, slen);
					if(align == SLIM_STYLE_ENUM_BOTTOM)
						align = SLIM_STYLE_ENUM_BASELINE;
				}
				if(align != SLIM_STYLE_ENUM_ANON){
					ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE, align, 0);
				}
			}
			break;
		case SLIM_TKID_HTAT_border:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			HTMLPageMaker_DefStyle_SetBorders(in_style_init, SLIM_STYLE_ENUM_SOLID, n, n, n, n);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_hspace:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT,
					SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT,
					SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_vspace:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
					SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
					SLIM_STYLE_UNIT_PX, n);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_INPUT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_TRANSPARENT);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, SLIM_FONT_SIZE_SMALL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_400);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_VARIANT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
#if 0
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STRETCH, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnumOrFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE_ADJUST, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_NONE, 0);
#endif
	ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, slim_nil);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_INPUT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, float_type, align, valign, input_type;
	slim_bool flottante;

	SLIM_INT_UNINITIALIZE(float_type);

	input_type = SLIM_PAGEINPUT_TEXT;
	flottante = slim_false;
	align = valign = SLIM_STYLE_ENUM_ANON;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID) {
		case SLIM_TKID_HTAT_type:
			input_type = slim_www_read_html_input_type(s, slen);
			break;
		case SLIM_TKID_HTAT_align:
			align = slim_www_read_align(s, slen);
			if(align == SLIM_STYLE_ENUM_LEFT || align == SLIM_STYLE_ENUM_RIGHT){
				flottante = slim_true;
				float_type = align;
			}else{
				if(align == SLIM_STYLE_ENUM_CENTER)
					align = SLIM_STYLE_ENUM_MIDDLE;
				else{
					align = slim_www_read_valign(s, slen);
					if(align == SLIM_STYLE_ENUM_BOTTOM)
						align = SLIM_STYLE_ENUM_BASELINE;
				}
				if (align != SLIM_STYLE_ENUM_ANON)
					valign = align;
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	/* a margin should not exist between adjacent images by default */
	if (input_type == SLIM_PAGEINPUT_IMAGE) {
		THTMLPageMaker_AttrStyle_IMG(self, in_box_pix, in_box, in_style_init);
		if (flottante)
			ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FLOAT, SLIM_FLAG_NONE, float_type);
		if (valign != SLIM_STYLE_ENUM_ANON)
			ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE, valign, 0);
	}
	/* label for button/submit/reset should be aligned center by default */
	if (input_type == SLIM_PAGEINPUT_BUTTON || input_type == SLIM_PAGEINPUT_SUBMIT || input_type == SLIM_PAGEINPUT_RESET) {
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_CENTER);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_INS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/* Ugh!: block? */
	ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE, SLIM_STYLE_TEXTDECOR_UNDERLINE);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_ISINDEX(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/* Ugh!: ? */
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_KBD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TFixedString fs;

	fs = TPageDepot_NewFixedString(THTMLPageMaker_PageDepot(self), SLIM_T("monospace"), 9);
	if (fs == slim_nil)
		return slim_false;
	ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, fs);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_LABEL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TEditorItem_Element *element;
	TPageEventTarget *evt;
	slim_bool valid = slim_false;
	slim_int pseudo;

	pseudo = SLIM_CSS_PSEUDO_NONE;

	if (in_box->uElement.fBase.fEditorElement) {
		/* dynamic style change */
		element = TPageEditor_LocateItem(self->fBase.fPageEditor, in_box->uElement.fBase.fEditorElement);
		if (element->fEventTarget) {
			evt = TPageDepot_LocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
			SLIM_DP(("<label> evt->fEventTargetFlag: %x", evt->fEventTargetFlag));
			if (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_FOCUS) {
				valid = slim_true;
				CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_focus);
			}
			TPageDepot_UnlocateItem(TPageMaker_PageDepot(self), element->fEventTarget);
		}
		TPageEditor_UnlocateItem(self->fBase.fPageEditor, in_box->uElement.fBase.fEditorElement);
	}

	THTMLPageMaker_DefStyle_Inline(self, in_style_init);
	ElementStyle_Init_SetPseudo(in_style_init, pseudo);
	
	if (valid) {
		THTMLPageMaker_SetCSSStyleX(self, in_style_init, in_box->uElement.fStyle, -1);
	}
#endif /* SLIM_CONFIG_USE_HBBTV */

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_LEGEND(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_LI(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, type;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	type = SLIM_STYLE_ENUM_ANON;
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_type:
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("square"))){
				type = SLIM_STYLE_ENUM_SQUARE;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("circle"))){
				type = SLIM_STYLE_ENUM_CIRCLE;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("disc"))){
				type = SLIM_STYLE_ENUM_DISC;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("1"))){
				type = SLIM_STYLE_ENUM_DECIMAL;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("a"))){
				type = SLIM_STYLE_ENUM_LOWER_ALPHA;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("A"))){
				type = SLIM_STYLE_ENUM_UPPER_ALPHA;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("i"))){
				type = SLIM_STYLE_ENUM_LOWER_ROMAN;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("I"))){
				type = SLIM_STYLE_ENUM_UPPER_ROMAN;
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	if (type != SLIM_STYLE_ENUM_ANON)
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_LIST_STYLE_TYPE, SLIM_FLAG_NONE, type);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_LI(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_LIST_ITEM);

	if (THTMLPageMaker_ListDepth(self, in_box_pix, slim_nil) == 0){
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_LIST_STYLE_POSITION, SLIM_FLAG_NONE,
			SLIM_STYLE_ENUM_INSIDE);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_LINK(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_MAP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_MARK(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HTML, SLIM_TKID_HTCL_yellow);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_BLACK);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_MARQUEE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int slen, tlen, n;
	TColor color;
	slim_bool percent, height_specified, direction_ud;

	height_specified = direction_ud = slim_false;
	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)) {
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID) {
		case SLIM_TKID_HTAT_behavior:
			if (slim_ss_istreq_ss(s, slen, SLIM_T("scroll"), 6)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SCROLL);
			} else if (slim_ss_istreq_ss(s, slen, SLIM_T("slide"), 5)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SLIDE);
			} else if (slim_ss_istreq_ss(s, slen, SLIM_T("alternate"), 9)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ALTERNATE);
			}
			break;
		case SLIM_TKID_HTAT_direction:
			if (slim_ss_istreq_ss(s, slen, SLIM_T("left"), 4)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_RTL);
			} else if (slim_ss_istreq_ss(s, slen, SLIM_T("right"), 5)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_LTR);
			} else if (slim_ss_istreq_ss(s, slen, SLIM_T("down"), 4)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_DOWN);
				direction_ud = slim_true;
			} else if (slim_ss_istreq_ss(s, slen, SLIM_T("up"), 2)) {
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_UP);
				direction_ud = slim_true;
			}
			break;
		case SLIM_TKID_HTAT_loop:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t && n > 0) {
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_LOOP, SLIM_STYLE_UNIT_NONE,
					SLIM_STYLE_ENUM_ANON, n);
			}
			break;
		case SLIM_TKID_HTAT_scrollamount:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t && n >= 0) {
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MARQUEE_INCREMENT, SLIM_STYLE_UNIT_PX, n);
			}
			break;
		case SLIM_TKID_HTAT_scrolldelay:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t && n > 0) {
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_WAP_MARQUEE_SPEED, SLIM_STYLE_UNIT_NONE,
					SLIM_STYLE_ENUM_ANON, n);
			}
			break;
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
				height_specified = slim_true;
			}
			break;
		case SLIM_TKID_HTAT_hspace:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT,
				SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT,
				SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_vspace:
			n = slim_www_ss_atoui(s, slen, slim_nil, slim_nil);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
				SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
				SLIM_STYLE_UNIT_PX, n);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	if (direction_ud) {
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_MARQUEE_BLOCK);
		if (!height_specified) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, 200); /* Ugh!: config */
		}
	} else {
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_MARQUEE_LINE);
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_MARQUEE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BLOCK);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_X, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_HIDDEN);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_Y, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_HIDDEN);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_META(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_NAV(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_NOBR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NOWRAP);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_NOEMBED(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
#ifdef SLIM_CONFIG_USE_NSPLUGIN
	if (TBrowserPane_EnableEmbed(TPageMaker_Pane(self)))
		THTMLPageMaker_DefStyle_NeverDisplayed(self, in_style_init);
#endif
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_NOFRAMES(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
							   TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, text_align, valign;
	TColor color;
	slim_bool percent;
	
	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			text_align = slim_www_read_x_align(s, slen);
			if(text_align == SLIM_STYLE_ENUM_ANON){
				text_align = slim_www_read_valign(s, slen);
				if(text_align == SLIM_STYLE_ENUM_MIDDLE)
					text_align = SLIM_STYLE_ENUM_CENTER;
			}
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_valign:
			valign = slim_www_read_valign(s, slen);
			switch(valign){
			case SLIM_STYLE_ENUM_TOP:
			case SLIM_STYLE_ENUM_MIDDLE:
			case SLIM_STYLE_ENUM_BOTTOM:
			case SLIM_STYLE_ENUM_BASELINE:
				break;
			default:
				valign = SLIM_STYLE_ENUM_ANON;
				break;
			}
			if (valign != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
				valign, 0);
			break;
			case SLIM_TKID_HTAT_height:
				if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
					if (percent) {
						ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
							SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
					} else {
						ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
					}
				}
				break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_NOFRAMES(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int margin_width, margin_height, denom;

	if (TBrowserPane_EnableFrameSet(TPageMaker_Pane(self)))
	{
		THTMLPageMaker_DefStyle_NeverDisplayed(self, in_style_init);
	return slim_true;
	}


	
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (THTMLPageMaker_PageLayout(self)->fReqMarginWidth != -1)
		margin_width = THTMLPageMaker_PageLayout(self)->fReqMarginWidth;
	else
		margin_width = TBrowserPane_CanvasMarginWidth(TPageMaker_Pane(&self->fBase));
	if (THTMLPageMaker_PageLayout(self)->fReqMarginHeight != -1)
		margin_height = THTMLPageMaker_PageLayout(self)->fReqMarginHeight;
	else
		margin_height = TBrowserPane_CanvasMarginHeight(TPageMaker_Pane(&self->fBase));
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP, SLIM_STYLE_UNIT_PX, margin_height);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_UNIT_PX, margin_width);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_UNIT_PX, margin_height);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_STYLE_UNIT_PX, margin_width);
	
	if (TBrowserPane_RestrictHSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT,
				THTMLPageMaker_CompactStylePref(self).fCanvasHorzMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasHorzMargin, denom));
		}
	}
	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fCanvasVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fCanvasVertMargin, denom));
		}
	}
	
	return slim_true;

}

slim_bool
THTMLPageMaker_Style_NOSCRIPT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
#ifdef SLIM_CONFIG_DOM
	if ((TPageDepot_CheckStartScript(THTMLPageMaker_PageDepot(self)) == SLIM_E_OK) ||
		TBrowserPane_IgnoreNOSCRIPT(TPageMaker_Pane(self))) {
		/* permit to execute <SCRIPT> || inhibit to display <NOSCRIPT> */
		THTMLPageMaker_DefStyle_NeverDisplayed(self, in_style_init);
	}
#endif
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_OBJECT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	if (in_box->uObjectElement.fObjectType == SLIM_TKID_HTEL_embed)
		return THTMLPageMaker_Style_EMBED(self, in_box_pix, in_box, in_style_init);
	else if (in_box->uObjectElement.fObjectType == SLIM_TKID_HTEL_iframe)
		return THTMLPageMaker_Style_IFRAME(self, in_box_pix, in_box, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_OBJECT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_AttrStyle_IMG(self, in_box_pix, in_box, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_List(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, type = SLIM_STYLE_ENUM_ANON;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_type:
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("square"))){
				type = SLIM_STYLE_ENUM_SQUARE;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("circle"))){
				type = SLIM_STYLE_ENUM_CIRCLE;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("disc"))){
				type = SLIM_STYLE_ENUM_DISC;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("1"))){
				type = SLIM_STYLE_ENUM_DECIMAL;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("a"))){
				type = SLIM_STYLE_ENUM_LOWER_ALPHA;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("A"))){
				type = SLIM_STYLE_ENUM_UPPER_ALPHA;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("i"))){
				type = SLIM_STYLE_ENUM_LOWER_ROMAN;
			}else if (slim_ss_streq_ss(s, slen, SLIM_SS("I"))){
				type = SLIM_STYLE_ENUM_UPPER_ROMAN;
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	if(type != SLIM_STYLE_ENUM_ANON)
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_LIST_STYLE_TYPE, SLIM_FLAG_NONE, type);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_List(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int type, depth, depth_dl, denom;
	THTMLElementInfo *info;

	depth = THTMLPageMaker_ListDepth(self, in_box_pix, &depth_dl);
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	if (depth + depth_dl == 1) {
		denom = THTMLPageMaker_StylePref(self).fListVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
				THTMLPageMaker_StylePref(self).fListVertMarginUnit,
				THTMLPageMaker_StylePref(self).fListTopMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
				THTMLPageMaker_StylePref(self).fListVertMarginUnit,
				THTMLPageMaker_StylePref(self).fListBottomMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
				THTMLPageMaker_StylePref(self).fListVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fListTopMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
				THTMLPageMaker_StylePref(self).fListVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fListBottomMargin, denom));
		}

		if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
			denom = THTMLPageMaker_CompactStylePref(self).fListVertMarginDenom;
			if (denom == 0) {
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
					THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
					THTMLPageMaker_CompactStylePref(self).fListVertMargin);
				ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
					THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
					THTMLPageMaker_CompactStylePref(self).fListVertMargin);
			} else {
				ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
					THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fListVertMargin, denom));
				ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
					THTMLPageMaker_CompactStylePref(self).fListVertMarginUnit,
					SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fListVertMargin, denom));
			}
		}
	}
	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	if (info == SLIM_TOKEN_HTEL_ol){
		type = SLIM_STYLE_ENUM_DECIMAL;
	}else{
		switch (depth){
		case 1: type = SLIM_STYLE_ENUM_DISC; break;
		case 2: type = SLIM_STYLE_ENUM_CIRCLE; break;
		default: type = SLIM_STYLE_ENUM_SQUARE; break;
		}
	}
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_LIST_STYLE_TYPE, SLIM_FLAG_NONE, type);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_OPTGROUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_OPTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_OUTPUT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
							TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_P(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen, text_align;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			text_align = slim_www_read_x_align(s, slen);
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_P(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int denom;

	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	denom = THTMLPageMaker_StylePref(self).fPVertMarginDenom;
	if (denom == 0) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			THTMLPageMaker_StylePref(self).fPVertMarginUnit,
			THTMLPageMaker_StylePref(self).fPTopMargin);
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			THTMLPageMaker_StylePref(self).fPVertMarginUnit,
			THTMLPageMaker_StylePref(self).fPBottomMargin);
	} else {
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_TOP,
			THTMLPageMaker_StylePref(self).fPVertMarginUnit,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fPTopMargin, denom));
		ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_MARGIN_BOTTOM,
			THTMLPageMaker_StylePref(self).fPVertMarginUnit,
			SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_StylePref(self).fPBottomMargin, denom));
	}

	if (TBrowserPane_RestrictVSpace(TPageMaker_Pane(self))) {
		denom = THTMLPageMaker_CompactStylePref(self).fPVertMarginDenom;
		if (denom == 0) {
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fPVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fPVertMargin);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fPVertMarginUnit,
				THTMLPageMaker_CompactStylePref(self).fPVertMargin);
		} else {
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP,
				THTMLPageMaker_CompactStylePref(self).fPVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fPVertMargin, denom));
			ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM,
				THTMLPageMaker_CompactStylePref(self).fPVertMarginUnit,
				SLIM_DECIMAL_FIXED_POINT(THTMLPageMaker_CompactStylePref(self).fPVertMargin, denom));
		}
	}

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_PARAM(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_PLAINTEXT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_PRE(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_PRE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_PRE(self, in_style_init);
	return slim_true;
}

#define SLIM_HTML_STYLE_PROGBORDERCOLOR SLIM_COLOR_RGB(112, 128, 144) /* slategray */ 
slim_bool
THTMLPageMaker_Style_PROGRESS(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INLINE_BLOCK);

	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_WIDTH, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SOLID);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_PROGBORDERCOLOR);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_PROGBORDERCOLOR);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_PROGBORDERCOLOR);
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_HTML_STYLE_PROGBORDERCOLOR);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_Q(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_S(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_S(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SAMP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return THTMLPageMaker_Style_CODE(self, in_box_pix, in_box, in_style_init);
}

slim_bool
THTMLPageMaker_Style_SCRIPT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SECTION(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_Block(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SELECT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_TRANSPARENT);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, SLIM_FONT_SIZE_SMALL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_400);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_VARIANT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
#if 0
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STRETCH, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnumOrFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE_ADJUST, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_NONE, 0);
#endif
	ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, slim_nil);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SMALL(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_X_SMALLER, 0);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SOURCE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SPAN(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_STRIKE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_S(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_STRONG(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_STYLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SUB(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_SUB, 0);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_SMALLER, 0);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_SUP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_SUPER, 0);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_SMALLER, 0);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_TABLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n, err, cellspacing, align;
	TColor color;
	slim_bool border, percent;
	TURLString url;

	border = slim_false;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent) && n > 0) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_border:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s == t)
				n = 1;
			HTMLPageMaker_DefStyle_Set3DBorders(in_style_init, SLIM_STYLE_ENUM_OUTSET, n, n, n, n);
			border = slim_true;
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_background:
			if (slen <= 0)
				break;
			err = TPageDepot_NewURLString(THTMLPageMaker_PageDepot(self), TNetDoc_BaseURL(self->fBase.fNetDoc),
				s, slen, &url);
			if (err == SLIM_E_OK){
				ElementStyle_Init_AddEnumOrURL(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, SLIM_FLAG_NONE,
					SLIM_STYLE_ENUM_ANON, url);
			} else if (err == SLIM_E_NOMEM)
				goto memory_error;
			break;
		case SLIM_TKID_HTAT_align:
			align = slim_www_read_align(s, slen);
			if (align == SLIM_STYLE_ENUM_LEFT || align == SLIM_STYLE_ENUM_RIGHT) {
				/* left and right means float */
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FLOAT, SLIM_FLAG_NONE, align);
			} else if (align == SLIM_STYLE_ENUM_CENTER) {
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_LEFT, SLIM_FLAG_NONE,
												   SLIM_STYLE_ENUM_AUTO, 0);
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_FLAG_NONE,
												   SLIM_STYLE_ENUM_AUTO, 0);
			}
			break;
		case SLIM_TKID_HTAT_cellspacing:
			cellspacing = slim_www_ss_atoui(s, slen, &t, &tlen);
			ElementStyle_Init_AddIntegerPair(in_style_init, SLIM_STYLE_NAME_BORDER_SPACING, SLIM_FLAG_NONE,
				cellspacing, cellspacing, SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_bordercolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, color);
			}
			break;
		case SLIM_TKID_HTAT_frame:
			if (!border) {
				HTMLPageMaker_DefStyle_Set3DBorders(in_style_init, SLIM_STYLE_ENUM_OUTSET, 1, 1, 1, 1);
			}
			/* void|above|below|hsides|lhs|rhs|vsides|box|border */
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("void"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_false, slim_false, slim_false, slim_false);
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("above"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_true, slim_false, slim_false, slim_false);
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("below"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_false, slim_false, slim_true, slim_false);
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("hsides"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_true, slim_false, slim_true, slim_false);
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("lhs"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_false, slim_false, slim_false, slim_true);
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("rhs"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_false, slim_true, slim_false, slim_false);
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("vsides"))){
				HTMLPageMaker_DefStyle_SetTabelFrames(in_style_init, slim_false, slim_true, slim_false, slim_true);
			}
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
memory_error:
	TOutlineAttributesReader_End( &reader);
	return slim_false;
}

#define SLIM_HTMLPMAKER_TABLE_CELLSPACING_DEFAULT 2

slim_bool
THTMLPageMaker_Style_TABLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TElementStylePreference *style_pref;

	style_pref = in_style_init->fClass->fPreference;

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE);
	if (THTMLPageMaker_QuirksMode(self)) {
		ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE, style_pref->fFontSize);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_400);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_VARIANT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_FLAG_NONE, style_pref->fWhiteSpace);
		ElementStyle_Init_AddEnumOrFloat(in_style_init, SLIM_STYLE_NAME_LINE_HEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, 0);
		ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_EMPTY_CELLS, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_HIDE);
		/* Ugh!: TODO: text-transform, letter-spacing */
	}
	if (THTMLPageMaker_TableLayout(self) == SLIM_PREF_TABLELAYOUT_ASBLOCK) {
		ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);
	}
	ElementStyle_Init_AddIntegerPair(in_style_init, SLIM_STYLE_NAME_BORDER_SPACING, SLIM_FLAG_NONE,
		SLIM_HTMLPMAKER_TABLE_CELLSPACING_DEFAULT, SLIM_HTMLPMAKER_TABLE_CELLSPACING_DEFAULT, SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_TBODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, text_align, valign;
	TColor color;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			text_align = slim_www_read_x_align(s, slen);
			if(text_align == SLIM_STYLE_ENUM_ANON){
				text_align = slim_www_read_valign(s, slen);
				if(text_align == SLIM_STYLE_ENUM_MIDDLE)
					text_align = SLIM_STYLE_ENUM_CENTER;
			}
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_valign:
			valign = slim_www_read_valign(s, slen);
			switch(valign){
			case SLIM_STYLE_ENUM_TOP:
			case SLIM_STYLE_ENUM_MIDDLE:
			case SLIM_STYLE_ENUM_BOTTOM:
			case SLIM_STYLE_ENUM_BASELINE:
				break;
			default:
				valign = SLIM_STYLE_ENUM_ANON;
				break;
			}
			if (valign != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
					valign, 0);
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TBODY(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_ROW_GROUP);
	return slim_true;
}

static slim_bool
THTMLPageMaker_AttrStyle_TD_TABLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;
	TColor color;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_bordercolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, color);
			}
			break;
		case SLIM_TKID_HTAT_cellpadding:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_TOP, SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_RIGHT, SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_BOTTOM, SLIM_STYLE_UNIT_PX, n);
			ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_LEFT, SLIM_STYLE_UNIT_PX, n);
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

static slim_bool
THTMLPageMaker_AttrStyle_TD_TR(THTMLPageMaker *self, THTMLBox *in_tcell_box, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int  slen;
	TColor color;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_bordercolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, color);
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_TD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, text_align, valign, err;
	TColor color;
	TURLString url;
	slim_bool width_flag = slim_false;
	slim_pix table_pix, trow_pix, tr_pix;
	THTMLBox *table, *tr;
	THTMLElementInfo *info;
	slim_bool percent;

	tr_pix = THTMLPageMaker_ParentItem(self, in_box_pix);
	if (tr_pix) {
		trow_pix = THTMLPageMaker_ParentItem(self, tr_pix);
		if (trow_pix) {
			table_pix = THTMLPageMaker_ParentItem(self, trow_pix);
			if (table_pix) {
				table = THTMLPageMaker_LockItem(self, table_pix);
				info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)table);
				if (info == SLIM_TOKEN_HTEL_table)
					THTMLPageMaker_AttrStyle_TD_TABLE(self, table_pix, table, in_style_init);
				THTMLPageMaker_UnlockItem(self, table_pix);
			}
		}
		tr = THTMLPageMaker_LockItem(self, tr_pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)tr);
		if (info == SLIM_TOKEN_HTEL_tr)
			THTMLPageMaker_AttrStyle_TD_TR(self, in_box, tr_pix, tr, in_style_init);
		THTMLPageMaker_UnlockItem(self, tr_pix);
	}

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_background:
			if (slen <= 0)
				break;
			err = TPageDepot_NewURLString(THTMLPageMaker_PageDepot(self), TNetDoc_BaseURL(self->fBase.fNetDoc),
				s, slen, &url);
			if (err == SLIM_E_OK){
				ElementStyle_Init_AddEnumOrURL(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, SLIM_FLAG_NONE,
					SLIM_STYLE_ENUM_ANON, url);
			} else if (err == SLIM_E_NOMEM)
				goto memory_error;
			break;
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
					width_flag = slim_true;
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_align:
			text_align = slim_www_read_x_align(s, slen);
			if(text_align == SLIM_STYLE_ENUM_ANON){
				text_align = slim_www_read_valign(s, slen);
				if(text_align == SLIM_STYLE_ENUM_MIDDLE)
					text_align = SLIM_STYLE_ENUM_CENTER;
			}
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		case SLIM_TKID_HTAT_valign:
			valign = slim_www_read_valign(s, slen);
			switch(valign){
			case SLIM_STYLE_ENUM_TOP:
			case SLIM_STYLE_ENUM_MIDDLE:
			case SLIM_STYLE_ENUM_BOTTOM:
			case SLIM_STYLE_ENUM_BASELINE:
				break;
			default:
				valign = SLIM_STYLE_ENUM_ANON;
				break;
			}
			if (valign != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
					valign, 0);
			break;
		case SLIM_TKID_HTAT_bordercolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT) {
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_TOP_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_COLOR_HEX, color);
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BORDER_LEFT_COLOR, SLIM_STYLE_COLOR_HEX, color);
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);

	if (!width_flag) {
		TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
		while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
			switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
			case SLIM_TKID_HTAT_nowrap:
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_FLAG_NONE,
					SLIM_STYLE_ENUM_NOWRAP);
				break;
			}
		}
		TOutlineAttributesReader_End( &reader);
	}

	return slim_true;
memory_error:
	TOutlineAttributesReader_End( &reader);
	return slim_false;
}


slim_bool
THTMLPageMaker_Style_TD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_CELL);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_TOP, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_RIGHT, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_BOTTOM, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_PADDING_LEFT, SLIM_STYLE_UNIT_PX, 1);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INHERIT, 0);
	ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, 0);
	ElementStyle_Init_AddEnumOrURL(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, slim_nil);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BACKGROUND_REPEAT, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT);
	ElementStyle_Init_AddEnumOrScalarPair(in_style_init, SLIM_STYLE_NAME_BACKGROUND_POSITION, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, 0, 0, SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT);

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TEXTAREA(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TFixedString fs;

	ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_COLOR_TRANSPARENT);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_FONT_SIZE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, SLIM_FONT_SIZE_SMALL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_400);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_VARIANT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
#if 0
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STRETCH, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddEnumOrFloat(in_style_init, SLIM_STYLE_NAME_FONT_SIZE_ADJUST, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_NONE, 0);
#endif
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_X, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_OVERFLOW_Y, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO);
	fs = TPageDepot_NewFixedString(THTMLPageMaker_PageDepot(self), SLIM_T("monospace"), 9);
	if (fs){
		/* Ugh!: handle memerr */
		ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
			SLIM_STYLE_ENUM_ANON, fs);
	}
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TFOOT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_FOOTER_GROUP);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TH(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	slim_int save;

	save = ElementStyle_Init_StyleType(in_style_init);
	ElementStyle_Init_SetStyleType(in_style_init, SLIM_STYLE_TYPE_REPLACEINIT);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_X_CENTER);
	ElementStyle_Init_SetStyleType(in_style_init, save);

	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_WEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_700);
	THTMLPageMaker_Style_TD(self, in_box_pix, in_box, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_THEAD(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_HEADER_GROUP);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TIME(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TITLE(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_STYLE_READONLY, SLIM_STYLE_ENUM_NONE);
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_TR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n, text_align, valign, err;
	TColor color;
	TFixedString url;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_align:
			text_align = slim_www_read_x_align(s, slen);
			if(text_align == SLIM_STYLE_ENUM_ANON){
				text_align = slim_www_read_valign(s, slen);
				if(text_align == SLIM_STYLE_ENUM_MIDDLE)
					text_align = SLIM_STYLE_ENUM_CENTER;
			}
			if (text_align != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_TEXT_ALIGN, SLIM_FLAG_NONE, text_align);
			break;
		case SLIM_TKID_HTAT_bgcolor:
			color = slim_www_read_html_color(s, slen);
			if (color != SLIM_COLOR_TRANSPARENT)
				ElementStyle_Init_AddColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_HEX, color);
			break;
		case SLIM_TKID_HTAT_valign:
			valign = slim_www_read_valign(s, slen);
			switch(valign){
			case SLIM_STYLE_ENUM_TOP:
			case SLIM_STYLE_ENUM_MIDDLE:
			case SLIM_STYLE_ENUM_BOTTOM:
			case SLIM_STYLE_ENUM_BASELINE:
				break;
			default:
				valign = SLIM_STYLE_ENUM_ANON;
				break;
			}
			if (valign != SLIM_STYLE_ENUM_ANON)
				ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
					valign, 0);
			break;
		case SLIM_TKID_HTAT_background:
			if (slen <= 0)
				break;
			err = TPageDepot_NewURLString(THTMLPageMaker_PageDepot(self), TNetDoc_BaseURL(self->fBase.fNetDoc),
				s, slen, &url);
			if (err == SLIM_E_OK){
				ElementStyle_Init_AddEnumOrURL(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, SLIM_FLAG_NONE,
					SLIM_STYLE_ENUM_ANON, url);
			} else if (err == SLIM_E_NOMEM)
				goto memory_error;
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
memory_error:
	TOutlineAttributesReader_End( &reader);
	return slim_false;

}

slim_bool
THTMLPageMaker_Style_TR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_DISPLAY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TABLE_ROW);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INHERIT, 0);
	ElementStyle_Init_AddEnumOrColor(in_style_init, SLIM_STYLE_NAME_BACKGROUND_COLOR, SLIM_STYLE_COLOR_NONE,
		SLIM_STYLE_ENUM_INHERIT, SLIM_COLOR_TRANSPARENT);
	ElementStyle_Init_AddEnumOrURL(in_style_init, SLIM_STYLE_NAME_BACKGROUND_IMAGE, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, slim_nil);
	ElementStyle_Init_AddEnumOrInteger(in_style_init, SLIM_STYLE_NAME_VERTICAL_ALIGN, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, 0);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BACKGROUND_REPEAT, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT);
	ElementStyle_Init_AddEnumOrScalarPair(in_style_init, SLIM_STYLE_NAME_BACKGROUND_POSITION, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT, 0, 0, SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX);
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_INHERIT);

	return slim_true;
}

slim_bool
THTMLPageMaker_Style_TT(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	TFixedString fs;

	fs = TPageDepot_NewFixedString(THTMLPageMaker_PageDepot(self), SLIM_T("monospace"), 9);
	if (fs == slim_nil)
		return slim_false;
	ElementStyle_Init_AddEnumOrString(in_style_init, SLIM_STYLE_NAME_FONT_FAMILY, SLIM_FLAG_NONE,
		SLIM_STYLE_ENUM_ANON, fs);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_U(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_SetBitFlag(in_style_init, SLIM_STYLE_NAME_TEXT_DECORATION, SLIM_FLAG_NONE, SLIM_STYLE_TEXTDECOR_UNDERLINE);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_VAR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_FONT_STYLE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ITALIC);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_VIDEO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	/** @todo implement */
	return slim_true;
}

slim_bool
THTMLPageMaker_AttrStyle_VIDEO(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	TOutlineAttributesReader reader;
	slim_char *s;
	TOutlineNameID *id;
	slim_int slen, n;
	slim_bool percent;

	TOutlineAttributesReader_Start( &reader,TPageMaker_PageOutline(self), in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_width:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_WIDTH,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		case SLIM_TKID_HTAT_height:
			if (slim_www_read_width_height(s, slen, slim_false, &n, &percent)) {
				if (percent) {
					ElementStyle_Init_AddFloat(in_style_init, SLIM_STYLE_NAME_HEIGHT,
						SLIM_STYLE_UNIT_PERCENT, (slim_decimal_fixed_point)n);
				} else {
					ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, n);
				}
			}
			break;
		default:
			break;
		}
	}
	TOutlineAttributesReader_End( &reader);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_WBR(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	ElementStyle_Init_AddEnum(in_style_init, SLIM_STYLE_NAME_WHITE_SPACE, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_WIDTH, SLIM_STYLE_UNIT_PX, 0);
	ElementStyle_Init_AddInteger(in_style_init, SLIM_STYLE_NAME_HEIGHT, SLIM_STYLE_UNIT_PX, 0);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_XML(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_NeverDisplayed(self, in_style_init);
	return slim_true;
}

slim_bool
THTMLPageMaker_Style_XMP(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box,
	TElementStyleInitializer *in_style_init)
{
	THTMLPageMaker_DefStyle_PRE(self, in_style_init);
	return slim_true;
}


/* API */
slim_bool
THTMLPageMaker_CallStyleProc(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init,
		HTMLPageMaker_InitStyleProc *in_proc_array, slim_int in_array_size, slim_int in_id)
{

	if(in_id < 0 || in_array_size <= in_id || !in_proc_array[in_id])
		return slim_true;
	return in_proc_array[in_id](self, in_box_pix, in_box, in_style_init);
}

slim_bool
THTMLPageMaker_CallDefaultStyleProc(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	THTMLPageMakerClass *classe = (THTMLPageMakerClass *)(self->fBase.fClass);
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	SLIM_ASSERT(info != slim_nil);
	return THTMLPageMaker_CallStyleProc(self, in_box_pix, in_box, in_style_init,
		classe->fInitElementStyleProcTable, classe->fInitElementStyleProcTableSize, info->fBase.fID);
}

slim_bool
THTMLPageMaker_CallAttrStyleProc(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init)
{
	THTMLPageMakerClass *classe = (THTMLPageMakerClass *)(self->fBase.fClass);
	THTMLElementInfo *info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	SLIM_ASSERT(info != slim_nil);
	THTMLPageMaker_Style_DirAttr(self, in_box_pix, in_box, in_style_init, info->fBase.fID);
	return THTMLPageMaker_CallStyleProc(self, in_box_pix, in_box, in_style_init,
		classe->fInitAttrStyleProcTable, classe->fInitAttrStyleProcTableSize, info->fBase.fID);
}
