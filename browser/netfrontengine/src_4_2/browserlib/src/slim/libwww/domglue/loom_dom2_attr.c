/*
	loom_dom2_attr.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#define DOM2AttrInfo_GetItem(id) ((TDOM2AttrInfo *)&cSlim_Token_DOM2A[(id)])
#define TDOM2AttrInfo_GetItemName(self)	(DOM2AttrInfo_GetItemName((self)->fBase.fID))

static TDOMMethodInfo*
DOM2MethodInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc, sii_uc_split_ss *out_name)
{
	TDOM2MethodInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM2M_TOKENS)
			info = (TDOM2MethodInfo *)&cSlim_Token_DOM2M[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM2MethodInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = &in_entry->fMethodProcTable[info->fBase.fID];
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM2MethodInfo_GetItemName(info->fBase.fID),
				DOM2MethodInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMMethodInfo *)info;
}

static TDOMAttrInfo*
DOM2AttrInfo_FindEnum(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl, sii_uc_split_ss *out_name)
{
	TDOM2AttrInfo *info;

	if (in_s == slim_nil) {
		if (in_len < SLIM_TOKEN_DOM2A_TOKENS)
			info = (TDOM2AttrInfo *)&cSlim_Token_DOM2A[in_len];
		else
			info = slim_nil;
	} else {
		info = DOM2AttrInfo_CaseFindSS(in_s, in_len);
	}
	if (info) {
		if (out_proc) {
			*out_proc = in_entry->fAttrProcTable[info->fBase.fID];
		}
		if (out_vtbl) {
			*out_vtbl = slim_nil;
		}
		if (out_name) {
			SII_UC_SPLIT_SS_SET(*out_name, DOM2AttrInfo_GetItemName(info->fBase.fID),
				DOM2AttrInfo_GetItemNameLen(info->fBase.fID));
		}
	}
	return (TDOMAttrInfo *)info;
}

void
DOM2_MethodPreCheck(TScriptEngine self, TDOMObj in_obj, TDOMObj in_function, TDOMArgs *in_arg, slim_opaque in_opaque)
{
	/* check this object is DOM object or not */
	TScriptEngineClass *engine_class;
	TDOMMethodInfo *method_info = (TDOMMethodInfo*)(in_opaque);
	engine_class = TScriptEngine_Class(self);

	SLIM_ASSERT(TDOMObj_IsDOMObj(engine_class, in_obj));
#ifdef SLIM_CONFIG_LOOM_DEBUG
	{
		slim_int iftype, module;
		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		module = DOMIF_GetModuleNum(iftype);
		SLIM_ASSERT(module == 2);
	}
#endif
	if (!TScriptEngine_CheckSameOriginPolicy(self, in_obj, &method_info->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSOPSecurityException(self);
		return;
	}
}

void
TDOMModuleEntry_DOM2_Init(TDOMModuleEntry *self)
{
	self->fMethodFind = DOM2MethodInfo_FindEnum;
	self->fAttrFind = DOM2AttrInfo_FindEnum;
	self->fPreCheck = DOM2_MethodPreCheck;
	self->fCheckIF = TDOM2MethodAttrInfo_CheckIF;
	self->fHasInterfaceObject = TDOMModuleEntry_HasDOM2InterfaceObject;
	self->fInfo = (TDOMIFInfo *)gSlim_DOM2IFInfo;
	self->fItemSize = sizeof(gSlim_DOM2IFInfo[0]);

	TDOMModuleEntry_SetDOM2IFNameTable(self);
	TDOMModuleEntry_SetDOM2MethodProcTable(self);
	TDOMModuleEntry_SetDOM2AttrProcTable(self);
    TDOMModuleEntry_SetDOM2ClassTable(self);
}

/**
 * TDOM2AttrInfo_id => cssp_id or style_name.
 * cssp3.
 * see IdConvTable_ToDOM2AttrId()@loom_dom2_method.c.
 */

static slim_int
IdConvTable_ToCsspId(TDOM2AttrInfo *in_tokenInfo, slim_int *out_name)
{
	slim_int name, csspid;

	switch(in_tokenInfo->fBase.fID) {
	case SLIM_TKID_DOM2A_background:		  name = -2;									csspid = SLIM_TKID_CSSP_background; break;
	case SLIM_TKID_DOM2A_backgroundAttachment:name = SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT;	csspid = SLIM_TKID_CSSP_background_attachment; break;
	case SLIM_TKID_DOM2A_backgroundColor:     name = SLIM_STYLE_NAME_BACKGROUND_COLOR; 		csspid = SLIM_TKID_CSSP_background_color; break;
	case SLIM_TKID_DOM2A_backgroundImage:     name = SLIM_STYLE_NAME_BACKGROUND_IMAGE; 		csspid = SLIM_TKID_CSSP_background_image; break;
	case SLIM_TKID_DOM2A_backgroundPosition:  name = SLIM_STYLE_NAME_BACKGROUND_POSITION; 	csspid = SLIM_TKID_CSSP_background_position; break;
	case SLIM_TKID_DOM2A_backgroundRepeat:    name = SLIM_STYLE_NAME_BACKGROUND_REPEAT;		csspid = SLIM_TKID_CSSP_background_repeat; break;
	case SLIM_TKID_DOM2A_border:              name = -2;									csspid = SLIM_TKID_CSSP_border; break;
	case SLIM_TKID_DOM2A_borderBottom:        name = -2;									csspid = SLIM_TKID_CSSP_border_bottom; break;
	case SLIM_TKID_DOM2A_borderBottomWidth:   name = SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH; 	csspid = SLIM_TKID_CSSP_border_bottom_width; break;
	case SLIM_TKID_DOM2A_borderColor:         name = -1;									csspid = SLIM_TKID_CSSP_border_color; break;
	case SLIM_TKID_DOM2A_borderLeft:          name = -2;									csspid = SLIM_TKID_CSSP_border_left; break;
	case SLIM_TKID_DOM2A_borderLeftWidth:     name = SLIM_STYLE_NAME_BORDER_LEFT_WIDTH;		csspid = SLIM_TKID_CSSP_border_left_width; break;
	case SLIM_TKID_DOM2A_borderRight:         name = -2;									csspid = SLIM_TKID_CSSP_border_right; break;
	case SLIM_TKID_DOM2A_borderRightWidth:    name = SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH;	csspid = SLIM_TKID_CSSP_border_right_width; break;
	case SLIM_TKID_DOM2A_borderStyle:         name = -1;									csspid = SLIM_TKID_CSSP_border_style; break;
	case SLIM_TKID_DOM2A_borderTop:           name = -2;									csspid = SLIM_TKID_CSSP_border_top; break;
	case SLIM_TKID_DOM2A_borderTopWidth:      name = SLIM_STYLE_NAME_BORDER_TOP_WIDTH;		csspid = SLIM_TKID_CSSP_border_top_width; break;
	case SLIM_TKID_DOM2A_borderWidth:         name = -1;									csspid = SLIM_TKID_CSSP_border_width; break;
	case SLIM_TKID_DOM2A_color:               name = SLIM_STYLE_NAME_COLOR;					csspid = SLIM_TKID_CSSP_color; break;
	case SLIM_TKID_DOM2A_font:                name = -2;									csspid = SLIM_TKID_CSSP_font; break;
	case SLIM_TKID_DOM2A_fontFamily:          name = SLIM_STYLE_NAME_FONT_FAMILY;			csspid = SLIM_TKID_CSSP_font_family; break;
	case SLIM_TKID_DOM2A_fontSize:            name = SLIM_STYLE_NAME_FONT_SIZE;				csspid = SLIM_TKID_CSSP_font_size; break;
	case SLIM_TKID_DOM2A_fontStyle:           name = SLIM_STYLE_NAME_FONT_STYLE;			csspid = SLIM_TKID_CSSP_font_style; break;
	case SLIM_TKID_DOM2A_fontVariant:         name = SLIM_STYLE_NAME_FONT_VARIANT;			csspid = SLIM_TKID_CSSP_font_variant; break;
	case SLIM_TKID_DOM2A_fontWeight:          name = SLIM_STYLE_NAME_FONT_WEIGHT;			csspid = SLIM_TKID_CSSP_font_weight; break;
	case SLIM_TKID_DOM2A_height:              name = SLIM_STYLE_NAME_HEIGHT;				csspid = SLIM_TKID_CSSP_height; break;
	case SLIM_TKID_DOM2A_listStyle:           name = -2;									csspid = SLIM_TKID_CSSP_list_style; break;
	case SLIM_TKID_DOM2A_listStyleImage:      name = SLIM_STYLE_NAME_LIST_STYLE_IMAGE;		csspid = SLIM_TKID_CSSP_list_style_image; break;
	case SLIM_TKID_DOM2A_listStylePosition:   name = SLIM_STYLE_NAME_LIST_STYLE_POSITION;	csspid = SLIM_TKID_CSSP_list_style_position; break;
	case SLIM_TKID_DOM2A_listStyleType:       name = SLIM_STYLE_NAME_LIST_STYLE_TYPE;		csspid = SLIM_TKID_CSSP_list_style_type; break;
	case SLIM_TKID_DOM2A_margin:              name = -1;									csspid = SLIM_TKID_CSSP_margin; break;
	case SLIM_TKID_DOM2A_marginBottom:        name = SLIM_STYLE_NAME_MARGIN_BOTTOM;			csspid = SLIM_TKID_CSSP_margin_bottom; break;
	case SLIM_TKID_DOM2A_marginLeft:          name = SLIM_STYLE_NAME_MARGIN_LEFT;			csspid = SLIM_TKID_CSSP_margin_left; break;
	case SLIM_TKID_DOM2A_marginRight:         name = SLIM_STYLE_NAME_MARGIN_RIGHT;			csspid = SLIM_TKID_CSSP_margin_right; break;
	case SLIM_TKID_DOM2A_marginTop:           name = SLIM_STYLE_NAME_MARGIN_TOP;			csspid = SLIM_TKID_CSSP_margin_top; break;
	case SLIM_TKID_DOM2A_padding:             name = -1;									csspid = SLIM_TKID_CSSP_padding; break;
	case SLIM_TKID_DOM2A_paddingBottom:       name = SLIM_STYLE_NAME_PADDING_BOTTOM;		csspid = SLIM_TKID_CSSP_padding_bottom; break;
	case SLIM_TKID_DOM2A_paddingLeft:         name = SLIM_STYLE_NAME_PADDING_LEFT;			csspid = SLIM_TKID_CSSP_padding_left; break;
	case SLIM_TKID_DOM2A_paddingRight:        name = SLIM_STYLE_NAME_PADDING_RIGHT;			csspid = SLIM_TKID_CSSP_padding_right; break;
	case SLIM_TKID_DOM2A_paddingTop:          name = SLIM_STYLE_NAME_PADDING_TOP;			csspid = SLIM_TKID_CSSP_padding_top; break;
	case SLIM_TKID_DOM2A_textAlign:           name = SLIM_STYLE_NAME_TEXT_ALIGN;			csspid = SLIM_TKID_CSSP_text_align; break;
	case SLIM_TKID_DOM2A_textDecoration:      name = SLIM_STYLE_NAME_TEXT_DECORATION;		csspid = SLIM_TKID_CSSP_text_decoration; break;
	case SLIM_TKID_DOM2A_textIndent:          name = SLIM_STYLE_NAME_TEXT_INDENT;			csspid = SLIM_TKID_CSSP_text_indent; break;
	case SLIM_TKID_DOM2A_textTransform:       name = SLIM_STYLE_NAME_TEXT_TRANSFORM;		csspid = SLIM_TKID_CSSP_text_transform; break;
	case SLIM_TKID_DOM2A_verticalAlign:       name = SLIM_STYLE_NAME_VERTICAL_ALIGN;		csspid = SLIM_TKID_CSSP_vertical_align; break;
	case SLIM_TKID_DOM2A_whiteSpace:          name = SLIM_STYLE_NAME_WHITE_SPACE;			csspid = SLIM_TKID_CSSP_white_space; break;
	case SLIM_TKID_DOM2A_width:               name = SLIM_STYLE_NAME_WIDTH;					csspid = SLIM_TKID_CSSP_width; break;
	case SLIM_TKID_DOM2A_display:             name = SLIM_STYLE_NAME_DISPLAY;				csspid = SLIM_TKID_CSSP_display; break;
	case SLIM_TKID_DOM2A_clear:               name = SLIM_STYLE_NAME_CLEAR;					csspid = SLIM_TKID_CSSP_clear; break;
	case SLIM_TKID_DOM2A_cssFloat:            name = SLIM_STYLE_NAME_FLOAT;					csspid = SLIM_TKID_CSSP_float; break;
	case SLIM_TKID_DOM2A_styleFloat:          name = SLIM_STYLE_NAME_FLOAT;					csspid = SLIM_TKID_CSSP_float; break;
	case SLIM_TKID_DOM2A_letterSpacing:       name = SLIM_STYLE_NAME_LETTER_SPACING;		csspid = SLIM_TKID_CSSP_letter_spacing; break;
	case SLIM_TKID_DOM2A_lineHeight:          name = SLIM_STYLE_NAME_LINE_HEIGHT;			csspid = SLIM_TKID_CSSP_line_height; break;
	case SLIM_TKID_DOM2A_wordSpacing:         name = SLIM_STYLE_NAME_WORD_SPACING;			csspid = SLIM_TKID_CSSP_word_spacing; break;
	case SLIM_TKID_DOM2A_borderBottomColor:   name = SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR;	csspid = SLIM_TKID_CSSP_border_bottom_color; break;
	case SLIM_TKID_DOM2A_borderBottomStyle:   name = SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE;	csspid = SLIM_TKID_CSSP_border_bottom_style; break;
	case SLIM_TKID_DOM2A_borderLeftColor:     name = SLIM_STYLE_NAME_BORDER_LEFT_COLOR;		csspid = SLIM_TKID_CSSP_border_left_color; break;
	case SLIM_TKID_DOM2A_borderLeftStyle:     name = SLIM_STYLE_NAME_BORDER_LEFT_STYLE;		csspid = SLIM_TKID_CSSP_border_left_style; break;
	case SLIM_TKID_DOM2A_borderRightColor:    name = SLIM_STYLE_NAME_BORDER_RIGHT_COLOR;	csspid = SLIM_TKID_CSSP_border_right_color; break;
	case SLIM_TKID_DOM2A_borderRightStyle:    name = SLIM_STYLE_NAME_BORDER_RIGHT_STYLE;	csspid = SLIM_TKID_CSSP_border_right_style; break;
	case SLIM_TKID_DOM2A_borderTopColor:      name = SLIM_STYLE_NAME_BORDER_TOP_COLOR;		csspid = SLIM_TKID_CSSP_border_top_color; break;
	case SLIM_TKID_DOM2A_borderTopStyle:      name = SLIM_STYLE_NAME_BORDER_TOP_STYLE;		csspid = SLIM_TKID_CSSP_border_top_style; break;
	case SLIM_TKID_DOM2A_fontSizeAdjust:      name = SLIM_STYLE_NAME_FONT_SIZE_ADJUST;		csspid = SLIM_TKID_CSSP_font_size_adjust; break;
	case SLIM_TKID_DOM2A_fontStretch:         name = SLIM_STYLE_NAME_FONT_STRETCH;			csspid = SLIM_TKID_CSSP_font_stretch; break;
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	case SLIM_TKID_DOM2A_bottom:              name = SLIM_STYLE_NAME_BOTTOM;				csspid = SLIM_TKID_CSSP_bottom; break;
	case SLIM_TKID_DOM2A_clip:                name = SLIM_STYLE_NAME_CLIP;					csspid = SLIM_TKID_CSSP_clip; break;
	case SLIM_TKID_DOM2A_left:                name = SLIM_STYLE_NAME_LEFT;					csspid = SLIM_TKID_CSSP_left; break;
	case SLIM_TKID_DOM2A_overflow:            name = -1;									csspid = SLIM_TKID_CSSP_overflow; break;
	case SLIM_TKID_DOM2A_position:            name = SLIM_STYLE_NAME_POSITION;				csspid = SLIM_TKID_CSSP_position; break;
	case SLIM_TKID_DOM2A_right:               name = SLIM_STYLE_NAME_RIGHT;					csspid = SLIM_TKID_CSSP_right; break;
	case SLIM_TKID_DOM2A_top:                 name = SLIM_STYLE_NAME_TOP;					csspid = SLIM_TKID_CSSP_top; break;
	case SLIM_TKID_DOM2A_visibility:          name = SLIM_STYLE_NAME_VISIBILITY;			csspid = SLIM_TKID_CSSP_visibility; break;
	case SLIM_TKID_DOM2A_zIndex:              name = SLIM_STYLE_NAME_Z_INDEX;				csspid = SLIM_TKID_CSSP_z_index; break;
#endif /* SLIM_CONFIG_CSS_LEVEL_1_POSITIONING */
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	case SLIM_TKID_DOM2A_borderCollapse:      name = SLIM_STYLE_NAME_BORDER_COLLAPSE;		csspid = SLIM_TKID_CSSP_border_collapse; break;
	case SLIM_TKID_DOM2A_borderSpacing:       name = SLIM_STYLE_NAME_BORDER_SPACING;		csspid = SLIM_TKID_CSSP_border_spacing; break;
	case SLIM_TKID_DOM2A_captionSide:         name = SLIM_STYLE_NAME_CAPTION_SIDE;			csspid = SLIM_TKID_CSSP_caption_side; break;
	case SLIM_TKID_DOM2A_direction:           name = SLIM_STYLE_NAME_DIRECTION;				csspid = SLIM_TKID_CSSP_direction; break;
	case SLIM_TKID_DOM2A_emptyCells:          name = SLIM_STYLE_NAME_EMPTY_CELLS;			csspid = SLIM_TKID_CSSP_empty_cells; break;
	case SLIM_TKID_DOM2A_markerOffset:        name = SLIM_STYLE_NAME_MARKER_OFFSET;			csspid = SLIM_TKID_CSSP_marker_offset; break;
	case SLIM_TKID_DOM2A_maxHeight:           name = SLIM_STYLE_NAME_MAX_HEIGHT;			csspid = SLIM_TKID_CSSP_max_height; break;
	case SLIM_TKID_DOM2A_maxWidth:            name = SLIM_STYLE_NAME_MAX_WIDTH;				csspid = SLIM_TKID_CSSP_max_width; break;
	case SLIM_TKID_DOM2A_minHeight:           name = SLIM_STYLE_NAME_MIN_HEIGHT;			csspid = SLIM_TKID_CSSP_min_height; break;
	case SLIM_TKID_DOM2A_minWidth:            name = SLIM_STYLE_NAME_MIN_WIDTH;				csspid = SLIM_TKID_CSSP_min_width; break;
	case SLIM_TKID_DOM2A_quotes:              name = SLIM_STYLE_NAME_QUOTES;				csspid = SLIM_TKID_CSSP_quotes; break;
	case SLIM_TKID_DOM2A_tableLayout:         name = SLIM_STYLE_NAME_TABLE_LAYOUT;			csspid = SLIM_TKID_CSSP_table_layout; break;
	case SLIM_TKID_DOM2A_textShadow:          name = SLIM_STYLE_NAME_TEXT_SHADOW;			csspid = SLIM_TKID_CSSP_text_shadow; break;
	case SLIM_TKID_DOM2A_unicodeBidi:         name = SLIM_STYLE_NAME_UNICODE_BIDI;			csspid = SLIM_TKID_CSSP_unicode_bidi; break;
	case SLIM_TKID_DOM2A_cursor:              name = SLIM_STYLE_NAME_CURSOR;				csspid = SLIM_TKID_CSSP_cursor; break;
	case SLIM_TKID_DOM2A_outline:             name = -2;									csspid = SLIM_TKID_CSSP_outline; break;
	case SLIM_TKID_DOM2A_outlineColor:        name = SLIM_STYLE_NAME_OUTLINE_COLOR;			csspid = SLIM_TKID_CSSP_outline_color; break;
	case SLIM_TKID_DOM2A_outlineStyle:        name = SLIM_STYLE_NAME_OUTLINE_STYLE;			csspid = SLIM_TKID_CSSP_outline_style; break;
	case SLIM_TKID_DOM2A_outlineWidth:        name = SLIM_STYLE_NAME_OUTLINE_WIDTH;			csspid = SLIM_TKID_CSSP_outline_width; break;
	case SLIM_TKID_DOM2A_marks:               name = -2;									csspid = SLIM_TKID_CSSP_marks; break;
	case SLIM_TKID_DOM2A_orphans:             name = -2;									csspid = SLIM_TKID_CSSP_orphans; break;
	case SLIM_TKID_DOM2A_page:                name = -2;									csspid = SLIM_TKID_CSSP_page; break;
	case SLIM_TKID_DOM2A_pageBreakAfter:      name = -2;									csspid = SLIM_TKID_CSSP_page_break_after; break;
	case SLIM_TKID_DOM2A_pageBreakBefore:     name = -2;									csspid = SLIM_TKID_CSSP_page_break_before; break;
	case SLIM_TKID_DOM2A_pageBreakInside:     name = -2;									csspid = SLIM_TKID_CSSP_page_break_inside; break;
	case SLIM_TKID_DOM2A_size:                name = -2;									csspid = SLIM_TKID_CSSP_size; break;
	case SLIM_TKID_DOM2A_widows:              name = -2;									csspid = SLIM_TKID_CSSP_widows; break;
	case SLIM_TKID_DOM2A_content:             name = SLIM_STYLE_NAME_CONTENT;				csspid = SLIM_TKID_CSSP_content; break;
	case SLIM_TKID_DOM2A_counterIncrement:    name = SLIM_STYLE_NAME_COUNTER_INCREMENT;		csspid = SLIM_TKID_CSSP_counter_increment; break;
	case SLIM_TKID_DOM2A_counterReset:        name = SLIM_STYLE_NAME_COUNTER_RESET;			csspid = SLIM_TKID_CSSP_counter_reset; break;
#endif /*  SLIM_CONFIG_CSS_LEVEL_2 */
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	case SLIM_TKID_DOM2A_overflowX:           name = SLIM_STYLE_NAME_OVERFLOW_X;			csspid = SLIM_TKID_CSSP_overflow_x; break;
	case SLIM_TKID_DOM2A_overflowY:           name = SLIM_STYLE_NAME_OVERFLOW_Y;			csspid = SLIM_TKID_CSSP_overflow_y; break;
#endif /*  SLIM_CONFIG_CSS_LEVEL_2 */
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY
	case SLIM_TKID_DOM2A_opacity:             name = SLIM_STYLE_NAME_OPACITY;				csspid = SLIM_TKID_CSSP_opacity; break;
#endif /* SLIM_CONFIG_CSS_LEVEL_3_OPACITY */
	default: name = -2; csspid = -3; break;
	}
	if (out_name)
		*out_name = name;
	return csspid;
}

static void
DOM2_DeleteStrings(TDOMString *in_str, slim_int in_num)
{
	slim_int i;
	for (i = 0; i < in_num; i++) {
		if (in_str[i]) {
			TDOMString_Delete(in_str[i]);
			in_str[i] = slim_nil;
		}
	}
}

static TDOMString
DOM2_CatSpacedStrings(TDOMString *in_str, slim_int in_num)
{
	slim_int i, len = 0;
	TDOMString ret;
    slim_char *s;

	for (i = 0; i < in_num; i++) {
		if (in_str[i]) {
			len += TDOMString_Length(in_str[i]);
			len++; /* spaces between properties */
		}
	}
	SLIM_ASSERT(len > 0);
	s = (slim_char*)slim_memory_alloc(len + 1);
	if (s == slim_nil) {
		DOM2_DeleteStrings(in_str, in_num);
		return slim_nil;
	}
	s[0] = SLIM_C('\0');
	for (i = 0; i < in_num; i++) {
		if (in_str[i]) {
			slim_strcat(s, TDOMString_Locate(in_str[i]));
            TDOMString_Unlocate(in_str[i]);
			slim_strcat(s, SLIM_T(" "));
		}
	}
	ret = DOMString_NewSS(s, len-1);
	slim_memory_free(s);
	DOM2_DeleteStrings(in_str, in_num);
	return ret;
}

static TDOMString
DOM2_Shorthand_NO(TPageEditor *in_editor, slim_pix in_element_pix, slim_int in_name)
{
	TCSSParser *css_parser;
	TStyleTuple tuple;
	TDOMString str;
	TString ts;
	TStringFormatCookie cookie;
	slim_bool quirks_fontsize;

	SLIM_ASSERT(in_name >= 0);
	tuple.uObject.fName = (slim_byte)in_name;
	if (!TPageEditor_ReadStyle(in_editor, in_element_pix, &tuple)) {
		if (!ElementStyle_GetInitialStyle(TPageEditor_ElementStyleClass(in_editor), in_name, &tuple)) {
			/* Ugh!: tuple is not correct */
		}
	}
	ts = String_NewSS(slim_nil, 0);
	if (!ts)
		return slim_nil;

	css_parser = &TPageEditor_PageDepot(in_editor)->fCSSParser;
	quirks_fontsize = TCSSParser_HTMLQuirksMode(css_parser) &&
		!(css_parser->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE);
	TString_ContinueFormat(ts, &cookie, 0);
	CSSDict_AddTupleString(ts, &cookie, &tuple, quirks_fontsize);
	TString_EndFormat(ts, &cookie);
	str = DOMString_NewTS(ts);
	TString_Delete(ts);
	return str;
}

static slim_bool
DOM2_TopRightBottomLeft(TDOMString *inout_str)
{
	if (inout_str[0] == slim_nil ||
		inout_str[1] == slim_nil ||
		inout_str[2] == slim_nil ||
		inout_str[3] == slim_nil) {
		DOM2_DeleteStrings(inout_str, 4);
		return slim_false;
	}
	if (TDOMString_EqualDS(inout_str[1], inout_str[3])) {
		TDOMString_Delete(inout_str[3]);
		inout_str[3] = slim_nil;
		if (TDOMString_EqualDS(inout_str[0], inout_str[2])) {
			TDOMString_Delete(inout_str[2]);
			inout_str[2] = slim_nil;
			if (TDOMString_EqualDS(inout_str[0], inout_str[1])) {
				TDOMString_Delete(inout_str[1]);
				inout_str[1] = slim_nil;
			}
		}
	}
	return slim_true;
}

static TDOMString
DOM2_Shorthand_TopRightBottomLeft(TPageEditor *in_editor, slim_pix in_element_pix,
	slim_int in_top, slim_int in_right, slim_int in_bottom, slim_int in_left)
{
	/* <border-color>{1,4} */
	/* <border-style>{1,4} */
	/* <border-width>{1,4} */
	/* <margin>{1,4} */
	/* <padding>{1,4} */
	enum { NUM_STR = 4 };
	TDOMString str[NUM_STR], ret;
	
	str[0] = DOM2_Shorthand_NO(in_editor, in_element_pix, in_top);
	str[1] = DOM2_Shorthand_NO(in_editor, in_element_pix, in_right);
	str[2] = DOM2_Shorthand_NO(in_editor, in_element_pix, in_bottom);
	str[3] = DOM2_Shorthand_NO(in_editor, in_element_pix, in_left);

	if (!DOM2_TopRightBottomLeft(str))
		return slim_nil;

	ret = DOM2_CatSpacedStrings(str, NUM_STR);
	return ret;
}

static TDOMString
DOM2_Shorthand_Overflow(TPageEditor *in_editor, slim_pix in_element_pix)
{
	/* [ visible | hidden | scroll | auto ]{1,2} */
	TDOMString str[2], ret;
	
	str[0] = DOM2_Shorthand_NO(in_editor, in_element_pix, SLIM_STYLE_NAME_OVERFLOW_X);
	str[1] = DOM2_Shorthand_NO(in_editor, in_element_pix, SLIM_STYLE_NAME_OVERFLOW_Y);
	if (str[0] == slim_nil || str[1] == slim_nil) {
		DOM2_DeleteStrings(str, 2);
		return slim_nil;
	}
	if (TDOMString_EqualDS(str[0], str[1])) {
		TDOMString_Delete(str[1]);
		str[1] = slim_nil;
	}
	ret = DOM2_CatSpacedStrings(str, 2);
	return ret;
}

static void 
DOM2_ReadCurrentStyle(TScriptEngine in_engine, TPageEditor *in_editor, slim_pix in_element_pix, TDOMBind *in_bind,
			   TDOMValue *out_val, TDOM2AttrInfo *in_info)
{
	TDOMString str;
	slim_int name;

	if (IdConvTable_ToCsspId(in_info, &name) >= 0 && name >= -1) {
		switch(in_info->fBase.fID) {
		case SLIM_TKID_DOM2A_borderColor:
			str = DOM2_Shorthand_TopRightBottomLeft(in_editor, in_element_pix, SLIM_STYLE_NAME_BORDER_TOP_COLOR,
				SLIM_STYLE_NAME_BORDER_RIGHT_COLOR, SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR, SLIM_STYLE_NAME_BORDER_LEFT_COLOR);
			break;
		case SLIM_TKID_DOM2A_borderStyle:
			str = DOM2_Shorthand_TopRightBottomLeft(in_editor, in_element_pix, SLIM_STYLE_NAME_BORDER_TOP_STYLE,
				SLIM_STYLE_NAME_BORDER_RIGHT_STYLE, SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE, SLIM_STYLE_NAME_BORDER_LEFT_STYLE);
			break;
		case SLIM_TKID_DOM2A_borderWidth:
			str = DOM2_Shorthand_TopRightBottomLeft(in_editor, in_element_pix, SLIM_STYLE_NAME_BORDER_TOP_WIDTH,
				SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH, SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH, SLIM_STYLE_NAME_BORDER_LEFT_WIDTH);
			break;
		case SLIM_TKID_DOM2A_margin:
			str = DOM2_Shorthand_TopRightBottomLeft(in_editor, in_element_pix, SLIM_STYLE_NAME_MARGIN_TOP,
				SLIM_STYLE_NAME_MARGIN_RIGHT, SLIM_STYLE_NAME_MARGIN_BOTTOM, SLIM_STYLE_NAME_MARGIN_LEFT);
			break;
		case SLIM_TKID_DOM2A_padding:
			str = DOM2_Shorthand_TopRightBottomLeft(in_editor, in_element_pix, SLIM_STYLE_NAME_PADDING_TOP,
				SLIM_STYLE_NAME_PADDING_RIGHT, SLIM_STYLE_NAME_PADDING_BOTTOM, SLIM_STYLE_NAME_PADDING_LEFT);
			break;
		case SLIM_TKID_DOM2A_overflow:
			str = DOM2_Shorthand_Overflow(in_editor, in_element_pix);
			break;
		default:
			SLIM_ASSERT(name >= 0);
			str = DOM2_Shorthand_NO(in_editor, in_element_pix, name);
			break;
		}
		if (str) {
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				SLIM_ASSERT(0); /* ugh!; */
			}
			return;
		} else if (name >= 0) {
			if (!TDOMValue_SetDOMString(in_engine, out_val, in_bind->fEmptyDOMString)) {
				SLIM_ASSERT(0); /* ugh!; */
			}
			return;
		}
	}
	TDOMValue_SetUndefined(out_val);
}


static slim_bool 
DOM2_ReadComputedStyle(TScriptEngine in_engine, TPageEditor *in_editor, slim_pix in_element_pix, TDOMBind *in_bind,
                                 TDOMValue *out_val, TDOM2AttrInfo *in_info)
{
	TDOMString str;
	TRect r;
	slim_int err;
	slim_int value;
	TDOMStringFormatCookie cookie;

	switch(in_info->fBase.fID) {
	case SLIM_TKID_DOM2A_width:
	case SLIM_TKID_DOM2A_height:
		if (in_element_pix && TPageEditor_ElementBindType(in_editor, in_element_pix) != SLIM_EDITOR_BIND_NONE) {
			if (!TPageEditor_ElementCheckFormatDone(in_editor, in_element_pix)) {
				in_editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}

			err = TPageEditor_ElementRect(in_editor, in_element_pix, SLIM_EDITOR_ELEMRECT_FLAG_CLIENT | SLIM_EDITOR_ELEMRECT_FLAG_SPECIALBODY, &r);
			if (err == SLIM_E_WOULDBLOCK) {
				in_editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
				TScriptEngine_WouldBlock(in_engine);
				return slim_false;
			}
			if (in_info->fBase.fID == SLIM_TKID_DOM2A_width) {
				value = r.fWidth;
			} else {
				SLIM_ASSERT(in_info->fBase.fID == SLIM_TKID_DOM2A_height);
				value = r.fHeight;
			}
			str = DOMString_NewCS(SLIM_T(""));
			if (!str)
				return slim_false;
			TDOMString_StartFormat(str, &cookie);
			if (!TDOMString_FormatInt(str, &cookie, value) ||
			    !TDOMString_FormatCS(str, &cookie, SLIM_T("px"))) {
				TDOMString_Delete(str);
				return slim_false;
			}
			TDOMString_EndFormat(str, &cookie);
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		} else {
			str = DOMString_NewCS(SLIM_T("0px"));
			if (!str || !TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				TDOMValue_SetNull(out_val);
				return slim_false;
			}
		}
		break;
	default:
		/* The values of ComputedStyle are basically same with values of CurrentStyle. */
		DOM2_ReadCurrentStyle(in_engine, in_editor, in_element_pix, in_bind, out_val, in_info);
		break;
	}
	return slim_true;
}

			 
static slim_bool
DOM2_ChangeStyle(TScriptEngine in_engine, TDOMObj in_obj, TNetDoc *in_netdoc,
	slim_pix in_outline_pix, TDOMValue *in_val, TDOM2AttrInfo *in_info)
{
	slim_int csspId, cur_val_len, value_len, err, chset;
	slim_bool applied;
	TPageDepot *depot;
#ifdef STB_PATCHES_PERFORMANCE_UPGRADE
	TPageOutline *outline;
#endif /*STB_PATCHES_PERFORMANCE_UPGRADE*/
	TString cur_val;
	TDOMString str;
	TCSSPropInfo *prop;
	slim_char *value_s;
	TBrowserPane *pane;
	TInvokerInfo invoker;
	THTMLPageMaker *maker;

	csspId = IdConvTable_ToCsspId(in_info, slim_nil);
	if (csspId < 0) {
		SLIM_DP(("DOM2_ChangeStyle: in_info is out of bound"));
		return slim_true;
	}
	depot = TNetDoc_PageDepot(in_netdoc);
	err = CSSParser_ReadInlineStyle(depot, in_netdoc, in_outline_pix, csspId, &cur_val, &cur_val_len);
	if (err != SLIM_E_OK) {
		return slim_false;
	}
	prop = CSSPropInfo_GetItem(csspId);
	str = TDOMValue_ToDOMString(in_engine, in_val);
	if (str == slim_nil) {
		TString_Delete(cur_val);
		return slim_false;
	}
	value_s = TDOMString_Lock(str);
	value_len = TDOMString_Length(str);
	if (cur_val_len == value_len && TString_EqualSS(cur_val, value_s, value_len)) {
		applied = slim_true;
	} else {
#ifdef STB_PATCHES_PERFORMANCE_UPGRADE
		outline = TNetDoc_PageOutline(in_netdoc);
		chset = TPageOutline_ContentStringCharSet(outline);
#else
		chset = TPageOutline_ContentStringCharSet(TNetDoc_PageOutline(in_netdoc));

#endif /*STB_PATCHES_PERFORMANCE_UPGRADE*/
		TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
		pane = TNetDoc_BrowserPane(in_netdoc);
		err = TPageMaker_SetStyleProperty(TBrowserPane_PageMaker(pane), in_outline_pix, prop, value_s, value_len, chset, slim_false, &invoker);
		if (err == SLIM_E_NOMEM) {
			applied = slim_false;
		} else {
			applied = slim_true;
			switch (csspId) {
				case SLIM_TKID_CSSP_position:
				case SLIM_TKID_CSSP_opacity:
#ifdef STB_PATCHES_PERFORMANCE_UPGRADE
					if (!TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix)) {
						break;
					}
#endif /*STB_PATCHES_PERFORMANCE_UPGRADE*/
					maker = (THTMLPageMaker *)TBrowserPane_PageMaker(pane);
					err = THTMLPageMaker_ApplyHTMLStyle(maker, in_outline_pix, slim_false);
					if (err == SLIM_E_NOMEM) {
						TScriptEngine_SetMemoryError(in_engine);
						applied = slim_false;
					} else if (err == SLIM_E_WOULDBLOCK) {
							TScriptEngine_WouldBlock(in_engine);
							applied = slim_false;
					}
				break;
			}
		}
	}
	TDOMString_Unlock(str);
	TDOMString_Delete(str);
	TString_Delete(cur_val);
	return applied;
}

static slim_int
DOM2_ReadInlineStyle(TScriptEngine in_engine, TDOMBind *in_bind, TNetDoc *in_netdoc, slim_pix in_outline_pix,
	TDOM2AttrInfo *in_info, TDOMValue *out_val)
{
	TPageDepot *depot;
	TDOMString dom_string;
	TString string;
	slim_int csspId, err, len;

	csspId = IdConvTable_ToCsspId(in_info, slim_nil);
	if (csspId < 0) {
		if (!TDOMValue_SetDOMString(in_engine, out_val, in_bind->fEmptyDOMString)) {
			SLIM_ASSERT(0); /* ugh!; */
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	}
	dom_string = slim_nil;
	depot = TNetDoc_PageDepot(in_netdoc);
	err = CSSParser_ReadInlineStyle(depot, in_netdoc, in_outline_pix, csspId, &string, &len);
	if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
		return err;
	}
	dom_string = DOMString_NewSS(TString_Lock(string), len);
	TString_Unlock(string);
	TString_Delete(string);
	if (!dom_string) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	if (!TDOMValue_SetNewDOMString(in_engine, out_val, dom_string)) {
		SLIM_ASSERT(0); /* ugh!; */
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}
				 
slim_bool
DOM2_RWAttr_DOMString_style(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int iftype, err;
	slim_pix element_pix, tree_pix;
	TNetDoc *netdoc;
	TPageEditor *editor;
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM2_RWAttr_DOMString_style);
    SLIM_DOM_DP_INFO(in_bind, in_objiftype, TDOM2AttrInfo_GetItemName(in_info), ("DOMBind::attribute DOM2_RWAttr_DOMString_style"));
    /* 
        Read & Write attribute
        CSS2Properties           ::azimuth (raises DOMException on setting),
                                   background (raises DOMException on setting),
                                   backgroundAttachment (raises DOMException on setting),
                                   backgroundColor (raises DOMException on setting),
                                   backgroundImage (raises DOMException on setting),
                                   backgroundPosition (raises DOMException on setting),
                                   backgroundRepeat (raises DOMException on setting),
                                   border (raises DOMException on setting),
                                   borderBottom (raises DOMException on setting),
                                   borderBottomColor (raises DOMException on setting),
                                   borderBottomStyle (raises DOMException on setting),
                                   borderBottomWidth (raises DOMException on setting),
                                   borderCollapse (raises DOMException on setting),
                                   borderColor (raises DOMException on setting),
                                   borderLeft (raises DOMException on setting),
                                   borderLeftColor (raises DOMException on setting),
                                   borderLeftStyle (raises DOMException on setting),
                                   borderLeftWidth (raises DOMException on setting),
                                   borderRight (raises DOMException on setting),
                                   borderRightColor (raises DOMException on setting),
                                   borderRightStyle (raises DOMException on setting),
                                   borderRightWidth (raises DOMException on setting),
                                   borderSpacing (raises DOMException on setting),
                                   borderStyle (raises DOMException on setting),
                                   borderTop (raises DOMException on setting),
                                   borderTopColor (raises DOMException on setting),
                                   borderTopStyle (raises DOMException on setting),
                                   borderTopWidth (raises DOMException on setting),
                                   borderWidth (raises DOMException on setting),
                                   bottom (raises DOMException on setting),
                                   captionSide (raises DOMException on setting),
                                   clear (raises DOMException on setting),
                                   clip (raises DOMException on setting),
                                   color (raises DOMException on setting),
                                   content (raises DOMException on setting),
                                   counterIncrement (raises DOMException on setting),
                                   counterReset (raises DOMException on setting),
                                   cssFloat (raises DOMException on setting),
                                   cssText (raises DOMException on setting),
                                   cue (raises DOMException on setting),
                                   cueAfter (raises DOMException on setting),
                                   cueBefore (raises DOMException on setting),
                                   cursor (raises DOMException on setting),
                                   direction (raises DOMException on setting),
                                   display (raises DOMException on setting),
                                   elevation (raises DOMException on setting),
                                   emptyCells (raises DOMException on setting),
                                   font (raises DOMException on setting),
                                   fontFamily (raises DOMException on setting),
                                   fontSize (raises DOMException on setting),
                                   fontSizeAdjust (raises DOMException on setting),
                                   fontStretch (raises DOMException on setting),
                                   fontStyle (raises DOMException on setting),
                                   fontVariant (raises DOMException on setting),
                                   fontWeight (raises DOMException on setting),
                                   height (raises DOMException on setting),
                                   left (raises DOMException on setting),
                                   letterSpacing (raises DOMException on setting),
                                   lineHeight (raises DOMException on setting),
                                   listStyle (raises DOMException on setting),
                                   listStyleImage (raises DOMException on setting),
                                   listStylePosition (raises DOMException on setting),
                                   listStyleType (raises DOMException on setting),
                                   margin (raises DOMException on setting),
                                   marginBottom (raises DOMException on setting),
                                   marginLeft (raises DOMException on setting),
                                   marginRight (raises DOMException on setting),
                                   marginTop (raises DOMException on setting),
                                   markerOffset (raises DOMException on setting),
                                   marks (raises DOMException on setting),
                                   maxHeight (raises DOMException on setting),
                                   maxWidth (raises DOMException on setting),
                                   minHeight (raises DOMException on setting),
                                   minWidth (raises DOMException on setting),
                                   opacity (raises DOMException on setting),
                                   orphans (raises DOMException on setting),
                                   outline (raises DOMException on setting),
                                   outlineColor (raises DOMException on setting),
                                   outlineStyle (raises DOMException on setting),
                                   outlineWidth (raises DOMException on setting),
                                   overflow (raises DOMException on setting),
                                   overflowX (raises DOMException on retrieval),
                                   overflowY (raises DOMException on retrieval),
                                   padding (raises DOMException on setting),
                                   paddingBottom (raises DOMException on setting),
                                   paddingLeft (raises DOMException on setting),
                                   paddingRight (raises DOMException on setting),
                                   paddingTop (raises DOMException on setting),
                                   page (raises DOMException on setting),
                                   pageBreakAfter (raises DOMException on setting),
                                   pageBreakBefore (raises DOMException on setting),
                                   pageBreakInside (raises DOMException on setting),
                                   pause (raises DOMException on setting),
                                   pauseAfter (raises DOMException on setting),
                                   pauseBefore (raises DOMException on setting),
                                   pitch (raises DOMException on setting),
                                   pitchRange (raises DOMException on setting),
                                   playDuring (raises DOMException on setting),
                                   position (raises DOMException on setting),
                                   quotes (raises DOMException on setting),
                                   richness (raises DOMException on setting),
                                   right (raises DOMException on setting),
                                   size (raises DOMException on setting),
                                   speak (raises DOMException on setting),
                                   speakHeader (raises DOMException on setting),
                                   speakNumeral (raises DOMException on setting),
                                   speakPunctuation (raises DOMException on setting),
                                   speechRate (raises DOMException on setting),
                                   stress (raises DOMException on setting),
                                   styleFloat (raises DOMException on setting),
                                   tableLayout (raises DOMException on setting),
                                   textAlign (raises DOMException on setting),
                                   textDecoration (raises DOMException on setting),
                                   textIndent (raises DOMException on setting),
                                   textShadow (raises DOMException on setting),
                                   textTransform (raises DOMException on setting),
                                   top (raises DOMException on setting),
                                   unicodeBidi (raises DOMException on setting),
                                   verticalAlign (raises DOMException on setting),
                                   visibility (raises DOMException on setting),
                                   voiceFamily (raises DOMException on setting),
                                   volume (raises DOMException on setting),
                                   whiteSpace (raises DOMException on setting),
                                   widows (raises DOMException on setting),
                                   width (raises DOMException on setting),
                                   wordSpacing (raises DOMException on setting),
                                   zIndex (raises DOMException on setting)
    */

	engine_class = TDOMBind_ScriptEngineClass(in_bind);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);

	if (in_info == SLIM_TOKEN_DOM2A_cssText) {
		TDOMBind *bind;
		slim_pix entry_pix;
		TDOMBindStyleEntry *entry;
		TDOMObj elem_obj;

		if (iftype == SLIM_DOM2_IF_CurrentStyle || iftype == SLIM_DOM2_IF_ComputedStyle) {
			if (in_get) {
				if (!TDOMValue_SetDOMString(in_engine, out_val, in_bind->fEmptyDOMString)) {
					SLIM_ASSERT(0); /* ugh!; */
					return slim_false;
				}
			}
			return slim_true;
		}

		TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
		entry = (TDOMBindStyleEntry *) TDOMBind_LocateEntry(bind, entry_pix);
		elem_obj = entry->fNodeObj;
		TDOMBind_UnlocateEntry(bind, entry_pix);

		err = DOMUtil_GetSetAttributeStr2(in_engine, elem_obj, SLIM_TOKEN_HTAT_style, out_val, in_get, slim_false);
		if (err == SLIM_E_NOMEM) {
			return slim_false;
		} else if (err != SLIM_E_OK) {
			if (!in_get) {
				return slim_false;
			}
		}
		return slim_true;
	}

	if (in_get) {
		if (iftype == SLIM_DOM2_IF_CSS2Properties) {
			err = DOM2_ReadInlineStyle(in_engine, in_bind, netdoc, tree_pix, in_info, out_val);
			return slim_true;
		}
		err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
		if (err != SLIM_E_OK) {
			return slim_false; /* would block */
		}
		if (element_pix == slim_pix_nil) {
			TDOMValue_SetUndefined(out_val);
			return slim_true;
		}
		if (iftype == SLIM_DOM2_IF_ComputedStyle) {
			if (!DOM2_ReadComputedStyle(in_engine, editor, element_pix, in_bind, out_val, in_info)) {
				return slim_false;
			}
		} else {
			SLIM_ASSERT(iftype == SLIM_DOM2_IF_CurrentStyle);
			DOM2_ReadCurrentStyle(in_engine, editor, element_pix, in_bind, out_val, in_info);
		}
	} else {
		if (iftype == SLIM_DOM2_IF_CurrentStyle || iftype == SLIM_DOM2_IF_ComputedStyle) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
			return slim_false;
		}
		if (!DOM2_ChangeStyle(in_engine, in_obj, netdoc, tree_pix, out_val, in_info)) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	}
	return slim_true;
}


slim_bool
DOM2_ROAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
#ifdef CONFIG_USE_CSS_STYLESHEET_TITLE_PIERIS_238267
	TScriptEngineClass *engine_class;
	slim_pix entry_pix, index_pix, outline_pix;
	TDOMBindEntry *entry;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	TPageStyle *page_style;
	TDOMString str;

    SLIM_ENTER(DOM2_ROAttr_DOMString);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_ROAttr_DOMString"));
	
    /* 
        Readonly attribute
        StyleSheet               ::href, title, type
    */
    SLIM_ASSERT(in_get);

	if (!out_val) {
		/* check readonly or not */
		return slim_false;
	}
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TDOMValue_SetNull(out_val);
		return slim_false;
	}

	entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
	entry = TDOMBind_LocateEntry(in_bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_INDEXED_OBJECT);
	index_pix = entry->fIndexedObj.fIndex;
	TDOMBind_UnlocateEntry(in_bind, entry_pix);

	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);
	page_style = TPageDepot_LockItem(depot, index_pix);
	if (TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED ||
		TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_LINKED) {
		outline_pix = (slim_pix)page_style->fIdentifier;
		if (outline_pix == slim_pix_nil || !TPageOutline_IsDOMReadableNode(outline, outline_pix)) {
			TPageDepot_UnlockItem(depot, index_pix);
			TDOMValue_SetUndefined(out_val);
			return slim_true;
		}
		/* title */
		if (in_info == SLIM_TOKEN_DOM2A_title) {
			if (!page_style->fTitle) {
				TPageDepot_UnlockItem(depot, index_pix);
				TDOMValue_SetUndefined(out_val);
				return slim_true;
			}
			str = DOMString_NewFS(page_style->fTitle);
			TPageDepot_UnlockItem(depot, index_pix);
			if (!str) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			if (!TDOMValue_SetNewDOMString(in_engine, out_val, str)) {
				SLIM_ASSERT(0); /* ugh!; */
			}
			return slim_true;
		}
	}
	TPageDepot_UnlockItem(depot, index_pix);
	TDOMValue_SetUndefined(out_val);
	return slim_true;
#else /* CONFIG_USE_CSS_STYLESHEET_TITLE_PIERIS_238267 */
    SLIM_ENTER(DOM2_ROAttr_DOMString);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_ROAttr_DOMString"));
    /* 
        Readonly attribute
        StyleSheet               ::href, title, type
    */
    SLIM_ASSERT(in_get);
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
	TDOMValue_SetUndefined(out_val);
	return slim_true;
#endif /* CONFIG_USE_CSS_STYLESHEET_TITLE_PIERIS_238267 */
}


slim_bool
DOM2_ROAttr_Node(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM2_ROAttr_Node);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_ROAttr_Node"));
    /* 
        Readonly attribute
        StyleSheet               ::ownerNode
    */
    SLIM_ASSERT(in_get);

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
	TDOMValue_SetUndefined(out_val);
	return slim_true;
}


slim_bool
DOM2_ROAttr_SimpleObj(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM2_ROAttr_SimpleObj);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_ROAttr_SimpleObj"));
    /* 
        Readonly attribute
        StyleSheet               ::media(MediaList), parentStyleSheet(StyleSheet)
    */
    SLIM_ASSERT(in_get);

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
	TDOMValue_SetUndefined(out_val);
	return slim_true;
}


slim_bool
DOM2_ROAttr_unsignedlong(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	slim_int length;

    SLIM_ENTER(DOM2_ROAttr_unsignedlong);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_ROAttr_unsignedlong"));
    /* 
        Readonly attribute
        MediaList                ::length
        StyleSheetList           ::length
    */
    SLIM_ASSERT(in_get);

	if (in_objiftype == SLIM_DOM2_IF_StyleSheetList) {
		DOMUtil_StyleSheetListLength(in_engine, in_obj, &length);
		return TDOMValue_SetInt(in_engine, out_val, length);
	}
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
	TDOMValue_SetUndefined(out_val);
	return slim_true;
}


slim_bool
DOM2_RWAttr_DOMString(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM2_RWAttr_DOMString);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_RWAttr_DOMString"));
    /* 
        Read & Write attribute
        MediaList                ::mediaText (raises DOMException on setting)
    */

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
	TDOMValue_SetUndefined(out_val);
	return slim_true;
}
#ifdef CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532
slim_bool
DOM2_RWAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
	TScriptEngineClass *engine_class;
	slim_pix entry_pix, index_pix, outline_pix;
	TDOMBindEntry *entry;
	TNetDoc *netdoc;
	TBrowserPane *pane;
	TPageOutline *outline;
	TPageDepot *depot;
	TPageStyle *page_style;
	slim_int err;
	slim_bool is_controllable_style, is_disabled;
    SLIM_ENTER(DOM2_RWAttr_boolean);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_RWAttr_boolean"));
    /* 
        Read & Write attribute
        StyleSheet               ::disabled
    */
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc)) {
		TDOMValue_SetUndefined(out_val);
		return slim_true;
	}

	entry_pix = TDOMObj_GetBindPix(engine_class, in_obj);
	entry = TDOMBind_LocateEntry(in_bind, entry_pix);
	SLIM_ASSERT(entry->fBase.fType == SLIM_DOM_BIND_TYPE_INDEXED_OBJECT);
	index_pix = entry->fIndexedObj.fIndex;
	TDOMBind_UnlocateEntry(in_bind, entry_pix);

	outline = TNetDoc_PageOutline(netdoc);
	depot = TNetDoc_PageDepot(netdoc);
	page_style = TPageDepot_LocateItem(depot, index_pix);
	is_controllable_style = (TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_EMBEDDED || TPageStyle_Source(page_style) == SLIM_PAGESTYLE_SRC_LINKED);
	if (is_controllable_style) {
		outline_pix = (slim_pix)page_style->fIdentifier;
		if (outline_pix == slim_pix_nil || !TPageOutline_IsDOMReadableNode(outline, outline_pix)) {
			TPageDepot_UnlocateItem(depot, index_pix);
			TDOMValue_SetUndefined(out_val);
			return slim_true;
		}
	}
		TPageDepot_UnlocateItem(depot, index_pix);
	if (is_controllable_style) {
		if (in_get) {
			TDOMValue_SetBool(out_val, TPageDepot_IsDisabledPageStyle(depot, index_pix));
		} else {
			pane = TNetDoc_BrowserPane(netdoc);
			is_disabled = TDOMValue_IsTrue(out_val);
			err = TPageMaker_SetStyleSheetDisabled(TBrowserPane_PageMaker(pane), index_pix, is_disabled);
			if (err != SLIM_E_OK) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_true;
			}
		}
		return slim_true;
	}
	TDOMValue_SetUndefined(out_val);
	return slim_true;
}
#else /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */
slim_bool
DOM2_RWAttr_boolean(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype,
	TDOM2AttrInfo *in_info, TDOMValue* out_val, slim_bool in_get)
{
    SLIM_ENTER(DOM2_RWAttr_boolean);
    SLIM_DOM_DP(in_bind, ("DOMBind::attribute DOM2_RWAttr_boolean"));
    /* 
        Read & Write attribute
        StyleSheet               ::disabled
    */
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(in_bind, SLIM_DOM_NOTIFY_NA_ATTR, in_objiftype, TDOM2AttrInfo_GetItemName(in_info));
	SLIM_ASSERT(out_val != slim_nil);
		TDOMValue_SetUndefined(out_val);
		return slim_true;
}
#endif /* CONFIG_USE_CSS_STYLESHEET_DISABLED_BUGZILLA_1532 */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

