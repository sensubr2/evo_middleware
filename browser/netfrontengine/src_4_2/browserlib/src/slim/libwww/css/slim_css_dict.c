/*
	slim_css_dict.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/cssp.h>
#include <slim/private/token/cssdm.h>
#include <slim/private/token/csspd.h>
#include <slim/private/token/csssc.h>

SLIM_PRIVATE SLIM_ROM slim_int cSlim_StyleNameToTKID[SLIM_STYLE_NAMES] = {
	SLIM_TKID_CSSP_background_attachment,
	SLIM_TKID_CSSP_background_color,
	SLIM_TKID_CSSP_background_image,
	SLIM_TKID_CSSP_background_position,
	SLIM_TKID_CSSP_background_repeat,
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_border_collapse,
	SLIM_TKID_CSSP_border_spacing,
#else
	-1, -1,
#endif
	SLIM_TKID_CSSP_border_top_color,
	SLIM_TKID_CSSP_border_right_color,
	SLIM_TKID_CSSP_border_bottom_color,
	SLIM_TKID_CSSP_border_left_color,
	SLIM_TKID_CSSP_border_top_style,
	SLIM_TKID_CSSP_border_right_style,
	SLIM_TKID_CSSP_border_bottom_style,
	SLIM_TKID_CSSP_border_left_style,
	SLIM_TKID_CSSP_border_top_width,
	SLIM_TKID_CSSP_border_right_width,
	SLIM_TKID_CSSP_border_bottom_width,
	SLIM_TKID_CSSP_border_left_width,
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_bottom,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	SLIM_TKID_CSSP_box_sizing,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_caption_side,
#else
	-1,
#endif
	SLIM_TKID_CSSP_clear,
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_clip,
#else
	-1,
#endif
	SLIM_TKID_CSSP_color,
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_content,
	SLIM_TKID_CSSP_counter_increment,
	SLIM_TKID_CSSP_counter_reset,
	SLIM_TKID_CSSP_cursor,
	SLIM_TKID_CSSP_direction,
#else
	-1, -1, -1, -1, -1,
#endif
	SLIM_TKID_CSSP_display,
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_empty_cells,
#else
	-1,
#endif
	SLIM_TKID_CSSP_float,
	SLIM_TKID_CSSP_font_family,
	SLIM_TKID_CSSP_font_size,
	SLIM_TKID_CSSP_font_size_adjust,
	SLIM_TKID_CSSP_font_stretch,
	SLIM_TKID_CSSP_font_style,
	SLIM_TKID_CSSP_font_variant,
	SLIM_TKID_CSSP_font_weight,
	-1, /* SLIM_STYLE_NAME_font_height */
	SLIM_TKID_CSSP_height,
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_left,
#else
	-1,
#endif
	SLIM_TKID_CSSP_letter_spacing,
	SLIM_TKID_CSSP_line_height,
	SLIM_TKID_CSSP_list_style_image,
	SLIM_TKID_CSSP_list_style_position,
	SLIM_TKID_CSSP_list_style_type,
	SLIM_TKID_CSSP_margin_top,
	SLIM_TKID_CSSP_margin_right,
	SLIM_TKID_CSSP_margin_bottom,
	SLIM_TKID_CSSP_margin_left,
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_marker_offset,
#else
	-1,
#endif
	SLIM_TKID_CSSP_marquee_direction,
	SLIM_TKID_CSSP_marquee_play_count,
	SLIM_TKID_CSSP_marquee_speed,
	SLIM_TKID_CSSP_marquee_style,
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_max_height,
	SLIM_TKID_CSSP_max_width,
	SLIM_TKID_CSSP_min_height,
	SLIM_TKID_CSSP_min_width,
#else
	-1, -1, -1, -1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_3_OPACITY
	SLIM_TKID_CSSP_opacity,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_outline_color,
	SLIM_TKID_CSSP_outline_style,
	SLIM_TKID_CSSP_outline_width,
#else
	-1, -1, -1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	SLIM_TKID_CSSP_outline_offset,
#else
	-1,
#endif
	SLIM_TKID_CSSP_overflow_style,
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	SLIM_TKID_CSSP_overflow_x,
	SLIM_TKID_CSSP_overflow_y,
#else
	-1, -1,
#endif
	SLIM_TKID_CSSP_padding_top,
	SLIM_TKID_CSSP_padding_right,
	SLIM_TKID_CSSP_padding_bottom,
	SLIM_TKID_CSSP_padding_left,
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_position,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_quotes,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_right,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_table_layout,
#else
	-1,
#endif
	SLIM_TKID_CSSP_text_align,
	SLIM_TKID_CSSP_text_decoration,
	SLIM_TKID_CSSP_text_indent,
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_text_shadow,
#else
	-1,
#endif
	SLIM_TKID_CSSP_text_transform,
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_top,
#else
	-1,
#endif
#ifdef SLIM_CONFIG_CSS_LEVEL_2
	SLIM_TKID_CSSP_unicode_bidi,
#else
	-1,
#endif
	SLIM_TKID_CSSP_vertical_align,
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_visibility,
#else
	-1,
#endif
	SLIM_TKID_CSSP_white_space,
	SLIM_TKID_CSSP_width,
	SLIM_TKID_CSSP_word_spacing,
	-1, /* SLIM_STYLE_NAME_X_LINE_COLOR */
	-1, /* SLIM_STYLE_NAME_X_MARQUEE_INCREMENT */
	-1, /* SLIM_STYLE_NAME_X_MAX_MARGIN_TOP */
	-1, /* SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT */
	-1, /* SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM */
	-1, /* SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT */
	-1, /* SLIM_STYLE_NAME_X_MAX_PADDING_TOP */
	-1, /* SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT */
	-1, /* SLIM_STYLE_NAME_X_MAX_PADDING_BOTTOM */
	-1, /* SLIM_STYLE_NAME_X_MAX_PADDING_LEFT */
	-1, /* SLIM_STYLE_NAME_X_TABLE_RULES */
	-1, /* SLIM_STYLE_NAME_X_TEXT_STATE */
#ifdef SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
	SLIM_TKID_CSSP_z_index,
#else
	-1,
#endif
	SLIM_TKID_CSSP__wap_marquee_style,
	SLIM_TKID_CSSP__wap_marquee_loop,
	SLIM_TKID_CSSP__wap_marquee_dir,
	SLIM_TKID_CSSP__wap_marquee_speed,
	SLIM_TKID_CSSP__wap_accesskey,
	SLIM_TKID_CSSP__wap_input_format,
	SLIM_TKID_CSSP__wap_input_required,
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	SLIM_TKID_CSSP_input_format,
#endif
#ifdef SLIM_CONFIG_CSS_EXTENSION_BROADCAST
	SLIM_TKID_CSSP_used_key_list,
	SLIM_TKID_CSSP_resolution,
	SLIM_TKID_CSSP_resolution_width,
	SLIM_TKID_CSSP_resolution_height,
#endif
#ifdef SLIM_CONFIG_CSS_NAV
	SLIM_TKID_CSSP_nav_up,
	SLIM_TKID_CSSP_nav_down,
	SLIM_TKID_CSSP_nav_left,
	SLIM_TKID_CSSP_nav_right,
#endif
};

SLIM_PRIVATE SLIM_ROM slim_int cSlim_StyleEnumToTKID[SLIM_STYLE_ENUMS] = {
	SLIM_TKID_CSSSV_100,
	SLIM_TKID_CSSSV_200,
	SLIM_TKID_CSSSV_300,
	SLIM_TKID_CSSSV_400,
	SLIM_TKID_CSSSV_500,
	SLIM_TKID_CSSSV_600,
	SLIM_TKID_CSSSV_700,
	SLIM_TKID_CSSSV_800,
	SLIM_TKID_CSSSV_900,
	SLIM_TKID_CSSSV_absolute,
	SLIM_TKID_CSSSV_alias,
	SLIM_TKID_CSSSV_all,
	SLIM_TKID_CSSSV_all_scroll,
	SLIM_TKID_CSSSV_armenian,
	SLIM_TKID_CSSSV_auto,
	SLIM_TKID_CSSSV_baseline,
	SLIM_TKID_CSSSV_bidi_override,
	SLIM_TKID_CSSSV_block,
	SLIM_TKID_CSSSV_bold,
	SLIM_TKID_CSSSV_bolder,
	SLIM_TKID_CSSSV_border_box,
	SLIM_TKID_CSSSV_both,
	SLIM_TKID_CSSSV_bottom,
	SLIM_TKID_CSSSV_capitalize,
	SLIM_TKID_CSSSV_cell,
	SLIM_TKID_CSSSV_center,
	SLIM_TKID_CSSSV_circle,
	SLIM_TKID_CSSSV_cjk_ideographic,
	SLIM_TKID_CSSSV_close_quote,
	SLIM_TKID_CSSSV_col_resize,
	SLIM_TKID_CSSSV_collapse,
	SLIM_TOKEN_CSSSV_ENUMS,	/* cols */
	SLIM_TKID_CSSSV_compact,
	SLIM_TKID_CSSSV_condensed,
	SLIM_TKID_CSSSV_content_box,
	SLIM_TKID_CSSSV_context_menu,
	SLIM_TKID_CSSSV_copy,
	SLIM_TKID_CSSSV_crosshair,
	SLIM_TKID_CSSSV_dashed,
	SLIM_TKID_CSSSV_decimal,
	SLIM_TKID_CSSSV_decimal_leading_zero,
	SLIM_TKID_CSSSV_default,
	SLIM_TKID_CSSSV_disc,
	SLIM_TKID_CSSSV_dotted,
	SLIM_TKID_CSSSV_double,
	SLIM_TKID_CSSSV_e_resize,
	SLIM_TKID_CSSSV_embed,
	SLIM_TKID_CSSSV_ew_resize,
	SLIM_TKID_CSSSV_expanded,
	SLIM_TKID_CSSSV_extra_condensed,
	SLIM_TKID_CSSSV_extra_expanded,
	SLIM_TKID_CSSSV_fixed,
	SLIM_TKID_CSSSV_forward,
	SLIM_TKID_CSSSV_georgian,
	SLIM_TKID_CSSSV_groove,
	SLIM_TOKEN_CSSSV_ENUMS,	/* groups */
	SLIM_TKID_CSSSV_hebrew,
	SLIM_TKID_CSSSV_help,
	SLIM_TKID_CSSSV_hidden,
	SLIM_TKID_CSSSV_hide,
	SLIM_TKID_CSSSV_hiragana,
	SLIM_TKID_CSSSV_hiragana_iroha,
	SLIM_TKID_CSSSV_inherit,
	SLIM_TKID_CSSSV_inline,
	SLIM_TKID_CSSSV_inline_block,
	SLIM_TKID_CSSSV_inline_table,
	SLIM_TKID_CSSSV_inset,
	SLIM_TKID_CSSSV_inside,
	SLIM_TKID_CSSSV_invert,
	SLIM_TKID_CSSSV_italic,
	SLIM_TKID_CSSSV_justify,
	SLIM_TKID_CSSSV_katakana,
	SLIM_TKID_CSSSV_katakana_iroha,
	SLIM_TKID_CSSSV_large,
	SLIM_TKID_CSSSV_larger,
	SLIM_TKID_CSSSV_left,
	SLIM_TKID_CSSSV_lighter,
	SLIM_TKID_CSSSV_list_item,
	SLIM_TKID_CSSSV_lower_alpha,
	SLIM_TKID_CSSSV_lower_greek,
	SLIM_TKID_CSSSV_lower_latin,
	SLIM_TKID_CSSSV_lower_roman,
	SLIM_TKID_CSSSV_lowercase,
	SLIM_TKID_CSSSV_ltr,
	SLIM_TKID_CSSSV_marker,
	SLIM_TKID_CSSSV_marquee_block,
	SLIM_TKID_CSSSV_marquee_line,
	SLIM_TKID_CSSSV_medium,
	SLIM_TKID_CSSSV_middle,
	SLIM_TKID_CSSSV_move,
	SLIM_TKID_CSSSV_n_resize,
	SLIM_TKID_CSSSV_narrower,
	SLIM_TKID_CSSSV_ne_resize,
	SLIM_TKID_CSSSV_nesw_resize,
	SLIM_TKID_CSSSV_no_close_quote,
	SLIM_TKID_CSSSV_no_drop,
	SLIM_TKID_CSSSV_no_open_quote,
	SLIM_TKID_CSSSV_no_repeat,
	SLIM_TKID_CSSSV_none,
	SLIM_TKID_CSSSV_normal,
	SLIM_TKID_CSSSV_not_allowed,
	SLIM_TKID_CSSSV_nowrap,
	SLIM_TKID_CSSSV_ns_resize,
	SLIM_TKID_CSSSV_nw_resize,
	SLIM_TKID_CSSSV_nwse_resize,
	SLIM_TKID_CSSSV_oblique,
	SLIM_TKID_CSSSV_open_quote,
	SLIM_TKID_CSSSV_outset,
	SLIM_TKID_CSSSV_outside,
	SLIM_TKID_CSSSV_pointer,
	SLIM_TKID_CSSSV_pre,
	SLIM_TKID_CSSSV_pre_line,
	SLIM_TKID_CSSSV_pre_wrap,
	SLIM_TKID_CSSSV_progress,
	SLIM_TKID_CSSSV_relative,
	SLIM_TKID_CSSSV_repeat,
	SLIM_TKID_CSSSV_repeat_x,
	SLIM_TKID_CSSSV_repeat_y,
	SLIM_TKID_CSSSV_reverse,
	SLIM_TKID_CSSSV_ridge,
	SLIM_TKID_CSSSV_right,
	SLIM_TKID_CSSSV_row_resize,
	SLIM_TOKEN_CSSSV_ENUMS,	/* rows */
	SLIM_TKID_CSSSV_rtl,
	SLIM_TKID_CSSSV_run_in,
	SLIM_TKID_CSSSV_s_resize,
	SLIM_TKID_CSSSV_scroll,
	SLIM_TKID_CSSSV_se_resize,
	SLIM_TKID_CSSSV_semi_condensed,
	SLIM_TKID_CSSSV_semi_expanded,
	SLIM_TKID_CSSSV_separate,
	SLIM_TKID_CSSSV_show,
	SLIM_TKID_CSSSV_small,
	SLIM_TKID_CSSSV_small_caps,
	SLIM_TKID_CSSSV_smaller,
	SLIM_TKID_CSSSV_solid,
	SLIM_TKID_CSSSV_square,
	SLIM_TKID_CSSSV_static,
	SLIM_TKID_CSSSV_sub,
	SLIM_TKID_CSSSV_super,
	SLIM_TKID_CSSSV_sw_resize,
	SLIM_TKID_CSSSV_table,
	SLIM_TKID_CSSSV_table_caption,
	SLIM_TKID_CSSSV_table_cell,
	SLIM_TKID_CSSSV_table_column,
	SLIM_TKID_CSSSV_table_column_group,
	SLIM_TKID_CSSSV_table_footer_group,
	SLIM_TKID_CSSSV_table_header_group,
	SLIM_TKID_CSSSV_table_row,
	SLIM_TKID_CSSSV_table_row_group,
	SLIM_TKID_CSSSV_text,
	SLIM_TKID_CSSSV_text_bottom,
	SLIM_TKID_CSSSV_text_top,
	SLIM_TKID_CSSSV_thick,
	SLIM_TKID_CSSSV_thin,
	SLIM_TKID_CSSSV_top,
	SLIM_TKID_CSSSV_ultra_condensed,
	SLIM_TKID_CSSSV_ultra_expanded,
	SLIM_TKID_CSSSV_upper_alpha,
	SLIM_TKID_CSSSV_upper_latin,
	SLIM_TKID_CSSSV_upper_roman,
	SLIM_TKID_CSSSV_uppercase,
	SLIM_TKID_CSSSV_vertical_text,
	SLIM_TKID_CSSSV_visible,
	SLIM_TKID_CSSSV_w_resize,
	SLIM_TKID_CSSSV_wait,
	SLIM_TKID_CSSSV_wider,
	SLIM_TKID_CSSSV_x_large,
	SLIM_TKID_CSSSV_x_small,
	SLIM_TKID_CSSSV_xx_large,
	SLIM_TKID_CSSSV_xx_small,
	SLIM_TKID_CSSSV__wap_marquee,
	SLIM_TKID_CSSSV_slide,
	SLIM_TKID_CSSSV_alternate,
	SLIM_TKID_CSSSV_infinite,
	SLIM_TKID_CSSSV_true,
	SLIM_TKID_CSSSV_false,
	SLIM_TOKEN_CSSSV_ENUMS,	/* up */
	SLIM_TOKEN_CSSSV_ENUMS,	/* down */
	SLIM_TKID_CSSSV_fast,
	SLIM_TKID_CSSSV_slow,
	SLIM_TKID_CSSSV_hand,
	SLIM_TKID_CSSSV_grab,
	SLIM_TKID_CSSSV_grabbing,
	SLIM_TKID_CSSSV_zoom_in,
	SLIM_TKID_CSSSV_zoom_out,
	SLIM_TKID_CSSSV_center,	/* Ugh!: x-center */
	SLIM_TOKEN_CSSSV_ENUMS,	/* x-larger */
	SLIM_TKID_CSSSV_left,	/* Ugh!: x-left */
	SLIM_TKID_CSSSV_right,	/* Ugh!: x-right */
	SLIM_TOKEN_CSSSV_ENUMS,	/* x-smaller */
	SLIM_TOKEN_CSSSV_ENUMS,	/* x-scroll */
	SLIM_TOKEN_CSSSV_ENUMS,	/* x-slide */
	SLIM_TKID_CSSSV_basic,
	SLIM_TKID_CSSSV_data_button,
	SLIM_TKID_CSSSV_numeric_tuning,
	SLIM_TKID_CSSSV_other_tuning,
	SLIM_TKID_CSSSV_special_1,
	SLIM_TKID_CSSSV_special_2,
	SLIM_TKID_CSSSV_special_3,
	SLIM_TKID_CSSSV_special_4,
	SLIM_TKID_CSSSV_misc,
	SLIM_TKID_CSSSV_240x160,
	SLIM_TKID_CSSSV_240x320,
	SLIM_TKID_CSSSV_240x480,
	SLIM_TKID_CSSSV_240x640,
	SLIM_TKID_CSSSV_240x800,
	SLIM_TKID_CSSSV_960x540,
	SLIM_TKID_CSSSV_720x480,
	SLIM_TKID_CSSSV_160x120,
	SLIM_TKID_CSSSV_160x240
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	,SLIM_TKID_CSSSV_numeric
	,SLIM_TKID_CSSSV_alpha_numeric
#endif
};

slim_char *
CSSDict_StyleEnumName(slim_int in_enum)
{
	slim_int id;

	id = cSlim_StyleEnumToTKID[in_enum];
	if (0 <= id && id < SLIM_TOKEN_CSSSV_ENUMS)
		return CSSSymValInfo_GetItemName(id);
	return SLIM_T("");
}

slim_int
CSSDict_StyleEnumNameLen(slim_int in_enum, slim_char **out_char)
{
	slim_int id;

	id = cSlim_StyleEnumToTKID[in_enum];
	if (0 <= id && id < SLIM_TOKEN_CSSSV_ENUMS) {
		*out_char = CSSSymValInfo_GetItemName(id);
		return CSSSymValInfo_GetItemNameLen(id);
	}
	*out_char = SLIM_T("");
	return 0;
}

/* local function */
static void
TCSSRuleResource_Tidy(TCSSRuleResource *iself, slim_bool in_new)
{
	SLIM_ENTER(TCSSRuleResource_Tidy);
	if (!in_new) {
		if (iself->fType == SLIM_CSS_RESOURCE_STRING) {
			if (iself->fResource.fString)
				TFixedString_Delete(iself->fResource.fString);
		} else {
			if (iself->fResource.fURL)
				TURLString_Delete(iself->fResource.fURL);
		}
	}
	slim_memset(iself, 0, sizeof(TCSSRuleResource));
	iself->fNextResource = slim_pix_nil;
	iself->fType = SLIM_CSS_RESOURCES;
}

/* hash common */
static slim_opaque
TCSSHash_GetHashKey(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static void *
TCSSHash_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TCSSDictVarBag_LocateItem((TCSSDictVarBag*)in_item_coll, (slim_pix)in_item);
}

static void
TCSSHash_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TCSSDictVarBag_UnlocateItem((TCSSDictVarBag*)in_item_coll, (slim_pix)in_item);
}


/* rule entry hash */
static slim_int
TCSSRuleEntryHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	return (slim_int)TCSSRuleEntry_GetSelectorHash(*(TCSSRuleEntry*)in_item_key);
}

static slim_int
TCSSRuleEntryHash_ExtHash(slim_opaque in_ext_key)
{
	return TCSSRuleEntryHash_ItemHash(slim_nil, in_ext_key);
}

static slim_bool
TCSSRuleEntryHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key,
						  slim_int in_full_hash)
{
	TCSSRuleEntry *item, *ext;
	item = (TCSSRuleEntry *)in_item_key;
	ext = (TCSSRuleEntry *)in_ext_key;
	if (item->fSelType == ext->fSelType) {
		if (item->fSelType == SLIM_CSS_SEL_TYPE_TK) {
			return (item->fSelId.fTK == ext->fSelId.fTK);
		} else {
			if ((item->fSelId.fFS == SLIM_CSS_SEL_NAME_ASTER) || (ext->fSelId.fFS == SLIM_CSS_SEL_NAME_ASTER))
				return (item->fSelId.fFS == ext->fSelId.fFS);
			else
				return TFixedString_EqualFS(item->fSelId.fFS, ext->fSelId.fFS);
		}
	}
	return slim_false;
}

/* rule sel hash */
static slim_int
TCSSRuleSelHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TCSSRuleSel *sel;
	sel = (TCSSRuleSel *)in_item_key;
	return sel->fHash;
}

slim_int
TCSSDict_RuleSelHash(TCSSDict *dict, TCSSRuleSel *sel, slim_int *out_hash)
{
	TCSSRulePrecSelInfo *prec_info;
	slim_pix info_pix, info_next;
	TCSSRulePrecSel *prec_sel;
	slim_pix prec_pix;
	slim_int flag, hash;
	slim_char *s;

	*out_hash = 0;
	if (sel->fPrecSel == slim_pix_nil)
		return SLIM_FLAG_NONE;

	flag = SLIM_FLAG_NONE;
	if (dict->fToken != slim_nil) {
		s = slim_vhandle_locate(dict->fToken);
	} else {
		s = slim_nil;
	}
	prec_pix = sel->fPrecSel;
	prec_sel = TCSSDict_LocateItem(dict, prec_pix);
	info_pix = prec_sel->fPrecSelInfo;
	while (info_pix != slim_pix_nil) {
		prec_info = TCSSDict_LocateItem(dict, info_pix);
		info_next = prec_info->fNextPrecSelInfo;
		*out_hash ^= 1 << prec_info->fType;
		switch (prec_info->fType) {
		case SLIM_CSS_PRECSEL_ID:
			SLIM_ASSERT(s != slim_nil);
			hash = slim_ss_ihash(s + prec_info->fVal.fID.fIDStr.off, prec_info->fVal.fID.fIDStr.len);
			*out_hash ^= hash;
			flag |= SLIM_CSS_RULESEL_ID_HASH(hash);
			break;
		case SLIM_CSS_PRECSEL_CLASS:
			SLIM_ASSERT(s != slim_nil);
			hash = slim_ss_ihash(s + prec_info->fVal.fClass.fClassStr.off, prec_info->fVal.fClass.fClassStr.len);
			*out_hash ^= hash;
			flag |= SLIM_CSS_RULESEL_CLASS_HASH(hash);
			break;
		case SLIM_CSS_PRECSEL_ATTR:
		case SLIM_CSS_PRECSEL_ATTR_EQUAL:
		case SLIM_CSS_PRECSEL_ATTR_INCLUDES:
		case SLIM_CSS_PRECSEL_ATTR_DASHMATCH:
		case SLIM_CSS_PRECSEL_NONE:
		case SLIM_CSS_PRECSEL_PSEUDO:
		case SLIM_CSS_PRECSEL_PSEUDO_FUNC:
#ifdef SLIM_CONFIG_CSS_LEVEL_3
		case SLIM_CSS_PRECSEL_ATTR_BEGINS:
		case SLIM_CSS_PRECSEL_ATTR_ENDS:
		case SLIM_CSS_PRECSEL_ATTR_CONTAINS:
#endif
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TCSSDict_UnlocateItem(dict, info_pix);
		info_pix = info_next;
	}
	TCSSDict_UnlocateItem(dict, prec_pix);
	if (dict->fToken != slim_nil) {
		slim_vhandle_unlocate(dict->fToken);
	}
	return flag;
}

static slim_int
TCSSRuleSelHash_ExtHash(slim_opaque in_ext_key)
{
	TCSSRuleSelHashArg *arg = (TCSSRuleSelHashArg *)in_ext_key;
	TCSSDict *dict = arg->fDict;
	TCSSRuleSel *sel = arg->fSel;
	slim_int hash;
	TCSSDict_RuleSelHash(dict, sel, &hash);
	return hash;
}

#define slim_ss_streq_ss_offlen(s, offlen1, offlen2) \
	slim_ss_streq_ss((s) + (offlen1)->off, (offlen1)->len, (s) + (offlen2)->off, (offlen2)->len)

static slim_bool
TCSSRuleSelHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key,
						  slim_int in_full_hash)
{
	TCSSDict *dict;
	TCSSRuleSel *cur_sel, *new_sel;
	TCSSRuleSelHashArg *arg = (TCSSRuleSelHashArg *)in_ext_key;
	cur_sel = (TCSSRuleSel *)in_item_key;
	dict = arg->fDict;
	new_sel = arg->fSel;

	/* check equality of sel, prec_sel, prec_sel_info */
	if ((cur_sel->fHash == in_full_hash) &&
		(new_sel->fSpecificity == cur_sel->fSpecificity) &&
		(new_sel->fPseudo == cur_sel->fPseudo) &&
		(new_sel->fPedigree == cur_sel->fPedigree)) {
		TCSSRulePrecSel *new_prec_sel, *cur_prec_sel;
		slim_pix new_prec_pix, cur_prec_pix, new_prec_next, cur_prec_next;
		slim_bool equal = slim_true;
		slim_char *s;
		if (dict->fToken != slim_nil) {
			s = slim_vhandle_locate(dict->fToken);
		} else {
			s = slim_nil;
		}
		new_prec_pix = new_sel->fPrecSel;
		cur_prec_pix = cur_sel->fPrecSel;
		while (equal && new_prec_pix != slim_pix_nil && cur_prec_pix != slim_pix_nil) {
			new_prec_sel = TCSSDict_LocateItem(dict, new_prec_pix);
			cur_prec_sel = TCSSDict_LocateItem(dict, cur_prec_pix);
			new_prec_next = new_prec_sel->fNextPrecSel;
			cur_prec_next = cur_prec_sel->fNextPrecSel;
			if ((new_prec_sel->fSelId.fTK == cur_prec_sel->fSelId.fTK) &&
				(new_prec_sel->fSelId.fFS == cur_prec_sel->fSelId.fFS) &&
				(new_prec_sel->fSelType == cur_prec_sel->fSelType) &&
				(new_prec_sel->fCombinator == cur_prec_sel->fCombinator)) {
				TCSSRulePrecSelInfo *new_prec_info, *cur_prec_info;
				slim_pix new_info_pix, cur_info_pix, new_info_next, cur_info_next;
				new_info_pix = new_prec_sel->fPrecSelInfo;
				cur_info_pix = cur_prec_sel->fPrecSelInfo;
				while (equal && new_info_pix != slim_pix_nil && cur_info_pix != slim_pix_nil) {
					new_prec_info = TCSSDict_LocateItem(dict, new_info_pix);
					cur_prec_info = TCSSDict_LocateItem(dict, cur_info_pix);
					new_info_next = new_prec_info->fNextPrecSelInfo;
					cur_info_next = cur_prec_info->fNextPrecSelInfo;
					if (new_prec_info->fType == cur_prec_info->fType) {
						switch (new_prec_info->fType) {
						case SLIM_CSS_PRECSEL_NONE:
							break;
						case SLIM_CSS_PRECSEL_ID:
							SLIM_ASSERT(s != slim_nil);
							equal =	slim_ss_streq_ss_offlen(s, &new_prec_info->fVal.fID.fIDStr,
															&cur_prec_info->fVal.fID.fIDStr);
							break;
						case SLIM_CSS_PRECSEL_CLASS:
							SLIM_ASSERT(s != slim_nil);
							equal =	slim_ss_streq_ss_offlen(s, &new_prec_info->fVal.fClass.fClassStr,
															&cur_prec_info->fVal.fClass.fClassStr);
							break;
						case SLIM_CSS_PRECSEL_ATTR:
						case SLIM_CSS_PRECSEL_ATTR_EQUAL:
						case SLIM_CSS_PRECSEL_ATTR_INCLUDES:
						case SLIM_CSS_PRECSEL_ATTR_DASHMATCH:
#ifdef SLIM_CONFIG_CSS_LEVEL_3
						case SLIM_CSS_PRECSEL_ATTR_BEGINS:
						case SLIM_CSS_PRECSEL_ATTR_ENDS:
						case SLIM_CSS_PRECSEL_ATTR_CONTAINS:
#endif
							SLIM_ASSERT(s != slim_nil);
							equal = slim_ss_streq_ss_offlen(s, &new_prec_info->fVal.fAttr.fAttrStr,
															&cur_prec_info->fVal.fAttr.fAttrStr) &&
								slim_ss_streq_ss_offlen(s, &new_prec_info->fVal.fAttr.fValStr,
														&cur_prec_info->fVal.fAttr.fValStr);
							break;
						case SLIM_CSS_PRECSEL_PSEUDO:
							equal =
								(new_prec_info->fVal.fPseudo.fPseudoId == cur_prec_info->fVal.fPseudo.fPseudoId) &&
								(new_prec_info->fVal.fPseudo.fPseudoBitPattern == cur_prec_info->fVal.fPseudo.fPseudoBitPattern);
							break;
						case SLIM_CSS_PRECSEL_PSEUDO_FUNC:
							SLIM_ASSERT(s != slim_nil);
							equal =
								(new_prec_info->fVal.fPseudoFunc.fPseudoId == cur_prec_info->fVal.fPseudoFunc.fPseudoId) &&
								slim_ss_streq_ss_offlen(s, &new_prec_info->fVal.fPseudoFunc.fArgStr,
														&cur_prec_info->fVal.fPseudoFunc.fArgStr);
							break;
						}
					} else {
						equal = slim_false;
					}
					TCSSDict_UnlocateItem(dict, new_info_pix);
					TCSSDict_UnlocateItem(dict, cur_info_pix);
					new_info_pix = new_info_next;
					cur_info_pix = cur_info_next;
				}
				equal &= (new_info_pix == cur_info_pix);
			} else {
				equal = slim_false;
			}
			TCSSDict_UnlocateItem(dict, new_prec_pix);
			TCSSDict_UnlocateItem(dict, cur_prec_pix);
			new_prec_pix = new_prec_next;
			cur_prec_pix = cur_prec_next;
		}
		if (dict->fToken != slim_nil) {
			slim_vhandle_unlocate(dict->fToken);
		}
		return (equal &= (new_prec_pix == cur_prec_pix));
	}
	return slim_false;
}

/* rule value hash */
static slim_int
TCSSRuleValueHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TCSSRuleValue *value = (TCSSRuleValue*)in_item_key;
#ifdef SLIM_CONFIG_CSS_KEEP_HASH
#ifdef SLIM_CONFIG_CSS_DEBUG
	slim_int hash;
	SLIM_ASSERT(value->fHasValidHash);
	hash = slim_ss_hash((slim_char*)&value->fTuple, TCSSRuleValue_TupleSize(value));
	SLIM_ASSERT(hash == value->fHashValue);
#endif
	return value->fHashValue;
#else
	return slim_ss_hash((slim_char*)&value->fTuple, TCSSRuleValue_TupleSize(value));
#endif
}

static slim_int
TCSSRuleValueHash_ExtHash(slim_opaque in_ext_key)
{
#ifdef SLIM_CONFIG_CSS_KEEP_HASH
	return ((TCSSRuleValue*)in_ext_key)->fHashValue;
#else
	return TCSSRuleValueHash_ItemHash(slim_nil, in_ext_key);
#endif
}

static slim_bool
TCSSRuleValueHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key,
						  slim_int in_full_hash)
{
	TCSSRuleValue *item, *ext;
	item = (TCSSRuleValue *)in_item_key;
	ext = (TCSSRuleValue *)in_ext_key;
#ifdef SLIM_CONFIG_CSS_KEEP_HASH
#ifdef SLIM_CONFIG_CSS_DEBUG
	SLIM_ASSERT(item->fHasValidHash && ext->fHasValidHash);
#endif
	if (item->fHashValue != ext->fHashValue)
		return slim_false;
#endif
	if (TCSSRuleValue_GetType(item) == TCSSRuleValue_GetType(ext)) {
		slim_byte *p1, *p2;
		p1 = (slim_byte*)&item->fTuple;
		p2 = (slim_byte*)&ext->fTuple;
		return (slim_memcmp(p1, p2, TCSSRuleValue_TupleSize(item)) == 0);
	}
	return slim_false;
}

slim_pix
TCSSRuleValueHash_Find(THash *iself, TCSSRuleValue *value, slim_int *out_hash) {
	return (slim_pix)THash_Find1(iself, (slim_opaque)value, out_hash);
}

/* look up hash */
static slim_int
TCSSLookUpHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TCSSStyleEntry *entry = (TCSSStyleEntry*)in_item_key;
	slim_int hash, i;
	
	for (hash = 0, i = 0; i < entry->fItems; i++) {
		hash += (hash ^ (hash >> 1)) + 314159 * ((slim_int)entry->fItem[i].fValuePix >> 2);
		while (hash >= 516595003)
			hash -= 516595003;
	}
	return hash;
}

static slim_int
TCSSLookUpHash_ExtHash(slim_opaque in_ext_key)
{
	TCSSStyleEntryHashArg *arg;
	TCSSStyleCascade *cascade;
	slim_int hash, i;

	arg = (TCSSStyleEntryHashArg *)in_ext_key;
	cascade = arg->fCascade;
	for (hash = 0, i = 0; i < cascade->fItems; i++) {
		hash += (hash ^ (hash >> 1)) + 314159 * ((slim_int)cascade->fItem[i].fValuePix >> 2);
		while (hash >= 516595003)
			hash -= 516595003;
	}
	return hash;
}

static slim_bool
TCSSLookUpHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key,
						  slim_int in_full_hash)
{
	TCSSStyleEntry *entry;
	TCSSStyleEntryItem *entry_item;
	TCSSStyleCascade *cascade;
	TCSSStyleCascadeItem *cascade_item;
	slim_int i;
	TCSSStyleEntryHashArg *arg;
	slim_bool result;

	arg = (TCSSStyleEntryHashArg *)in_ext_key;
	cascade = arg->fCascade;
	entry = (TCSSStyleEntry *)in_item_key;
	if (entry->fItems != cascade->fItems)
		return slim_false;

	/* item is array of style tuples */
	/* ext item is array of rule decls */
	for (i = 0; i < entry->fItems; i++) {
		entry_item = &entry->fItem[i];
		cascade_item = &cascade->fItem[i];
		result = ((entry_item->fValuePix == cascade_item->fValuePix) &&
				  (entry_item->fPseudo == cascade_item->fPseudo) &&
				  (entry_item->fSpecificity == cascade_item->fSpecificity));
		if (!result)
			return slim_false;
	}
	return slim_true;
}

slim_pix
TCSSLookUpHash_Find(THash *iself, TCSSStyleEntryHashArg *arg, slim_int *out_hash) {
	return (slim_pix)THash_Find1(iself, (slim_opaque)arg, out_hash);
}

/*          */
/* CSS Dict */
/*          */

/* API */
void
TCSSRuleEntry_Tidy(TCSSRuleEntry *iself)
{
	SLIM_ENTER(TCSSRuleEntry_Tidy);
	iself->fSelType = SLIM_CSS_SEL_TYPE_TK;
	iself->fSelId.fTK = SLIM_CSS_NO_TOKEN;
	iself->fSel = slim_pix_nil;
	iself->fHashNext = (slim_opaque)slim_nil; 
}

void
TCSSRuleSel_Tidy(TCSSRuleSel *iself)
{
	SLIM_ENTER(TCSSRuleSel_Tidy);
	iself->fSpecificity = SLIM_CSS_SPECIFICITY_NONE;
	iself->fPseudo = SLIM_CSS_PSEUDO_NONE;
	iself->fPedigree = 0;
	iself->fPrecSel = iself->fDeclList = iself->fNextSel = slim_pix_nil;
	iself->fHashNext = (slim_opaque)slim_nil;
}

void
TCSSRulePrecSel_Tidy(TCSSRulePrecSel *iself)
{
	SLIM_ENTER(TCSSRulePrecSel_Tidy);
	iself->fSelId.fTK = SLIM_CSS_NO_TOKEN;
	iself->fSelType = SLIM_CSS_SEL_TYPE_TK;
	iself->fCombinator = SLIM_CSS_COMBINATOR_NONE;
	iself->fHasIDClass = SLIM_FLAG_NONE;
	iself->fPrecSelInfo = iself->fNextPrecSel = slim_pix_nil;
}

void
TCSSRulePrecSelInfo_Tidy(TCSSRulePrecSelInfo *iself)
{
	SLIM_ENTER(TCSSRulePrecSelInfo_Tidy);
	iself->fType = SLIM_CSS_PRECSEL_NONE;
	slim_memset(&iself->fVal, 0, sizeof(iself->fVal));
	iself->fNextPrecSelInfo = slim_pix_nil;
}

void
TCSSRuleValue_Tidy(TCSSRuleValue* iself, TCSSRuleDecl *in_decl)
{
	slim_memset(&iself->fTuple, 0, sizeof(TStyleTuple));
	SLIM_ASSERT(in_decl->fPropId != SLIM_CSS_NO_TOKEN);
	iself->fTuple.uScalar.fEnum = SLIM_STYLE_ENUM_ANON;
	iself->fTuple.uScalar.fType = in_decl->fPropId->fStyleType;
	iself->fTuple.uScalar.fFlag = SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_CSS_KEEP_HASH
#ifdef SLIM_CONFIG_CSS_DEBUG
	iself->fHasValidHash = slim_false;
#endif
	/* iself->fHashValue;   no value can be the special one as 'initialized' */
#endif
}

void
TCSSRuleDecl_Tidy(TCSSRuleDecl *iself, TCSSPropInfo *in_info)
{
	SLIM_ENTER(TCSSRuleDecl_Tidy);
	iself->fPropId = in_info;
	iself->fSpecificity = SLIM_CSS_SPECIFICITY_NONE;
	iself->fFlag = SLIM_FLAG_NONE;
	iself->fValue = iself->fNextDecl = slim_pix_nil;
	TCSSRuleDecl_SetShorthandDefault(iself);
}

void
TCSSRuleDeclList_Tidy(TCSSRuleDeclList *iself)
{
	SLIM_ENTER(TCSSRuleDeclList_Tidy);
	iself->fFirstDecl = slim_pix_nil;
	iself->fLastDecl = slim_pix_nil;
	iself->fNextDeclList = slim_pix_nil;
	iself->fEquivDeclList = slim_pix_nil;
	iself->fShareChildDecl = slim_false;
}

void
TCSSRuleDecl_SetImportant(TCSSRuleDecl *iself, slim_int in_type)
{
	iself->fFlag |= SLIM_CSS_DECL_IMPORTANT;
	switch (in_type) {
	case SLIM_CSS_STYLE_TYPE_DEFAULT:
		SLIM_CSS_SPECIFICITY_SET_IMPORTANT(iself->fSpecificity, SLIM_CSS_STYLE_TYPE_IMPORTANT_DEFAULT);
		break;
	case SLIM_CSS_STYLE_TYPE_USER:
		SLIM_CSS_SPECIFICITY_SET_IMPORTANT(iself->fSpecificity, SLIM_CSS_STYLE_TYPE_IMPORTANT_USER);
		break;
	case SLIM_CSS_STYLE_TYPE_AUTHOR:
		SLIM_CSS_SPECIFICITY_SET_IMPORTANT(iself->fSpecificity, SLIM_CSS_STYLE_TYPE_IMPORTANT_AUTHOR);
		break;
	case SLIM_CSS_STYLE_TYPE_STYLEATTR:
		SLIM_CSS_SPECIFICITY_SET_IMPORTANT(iself->fSpecificity, SLIM_CSS_STYLE_TYPE_IMPORTANT_STYLEATTR);
		break;
	}
}

slim_bool
TCSSDict_Initialize(TCSSDict *iself, TCSSParser *in_parser, slim_bool in_fixed_string)
{
	slim_int max_entry_size, max_items_size;
	slim_bool result;

	SLIM_ENTER(TCSSDict_Initialize);

	iself->fDummyEntry = slim_pix_nil;
	iself->fCascade = slim_nil;
	iself->fNextIndexTable = slim_nil;
	iself->fCascadeForCache = slim_nil;
	iself->fNextIndexTableForCache = slim_nil;
	iself->fItemSortingBuf[0] = slim_nil;
	iself->fItemSortingBuf[1] = slim_nil;

	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_CSSDICT);
	result = TCSSDictVarBag_Initialize(&iself->fVarBag);
	if (!result) {
		SLIM_FROM_POP();
		return slim_false;
	}
	iself->fDummyEntry = TCSSDict_NewItem(iself, 1);
	if (iself->fDummyEntry == slim_pix_nil)
		goto memory_error;

	max_entry_size = SLIM_MEMORY_BSIZE - iself->fVarBag.fHeaderSize - SLIM_COLL_ROUNDUP(sizeof(TVarBagPage));
	iself->fMaxStyleEntryItems = (max_entry_size - SLIM_OFFSETOF(TCSSStyleEntry, fItem)) / (sizeof(TCSSStyleEntryItem));
	while (SLIM_COLL_ROUNDUP(CSSStyleEntry_Size(iself->fMaxStyleEntryItems)) > max_entry_size)
		iself->fMaxStyleEntryItems--;
	max_items_size = sizeof(TCSSStyleCascadeItem) * iself->fMaxStyleEntryItems;
	iself->fCascade = slim_handle_alloc(SLIM_OFFSETOF(TCSSStyleCascade, fItem) + max_items_size);
	if (iself->fCascade == slim_nil)
		goto memory_error;
	iself->fCascadeForCache = slim_handle_alloc(SLIM_OFFSETOF(TCSSStyleCascade, fItem) + max_items_size);
	if (iself->fCascadeForCache == slim_nil)
		goto memory_error;
	iself->fNextIndexTable = slim_handle_alloc(sizeof(slim_int) * iself->fMaxStyleEntryItems);
	if (iself->fNextIndexTable == slim_nil)
		goto memory_error;
	iself->fNextIndexTableForCache = slim_handle_alloc(sizeof(slim_int) * iself->fMaxStyleEntryItems);
	if (iself->fNextIndexTableForCache == slim_nil)
		goto memory_error;
	iself->fItemSortingBuf[0] = slim_handle_alloc(max_items_size);
	if (iself->fItemSortingBuf[0] == slim_nil)
		goto memory_error;
	iself->fItemSortingBuf[1] = slim_handle_alloc(max_items_size);
	if (iself->fItemSortingBuf[1] == slim_nil)
		goto memory_error;

	SLIM_FROM_POP();

	TCSSDict_SetFS(iself, in_fixed_string);
	iself->fParser = in_parser;
	iself->fResource = slim_pix_nil;
	iself->fToken = slim_nil;
	iself->fTokenLen = 0;
	THash_Initialize(&iself->fRuleHash, SLIM_CONFIG_CSS_HASHSIZE_RULE, SLIM_OFFSETOF(TCSSRuleEntry, fHashNext),
					 (slim_opaque)&iself->fVarBag, slim_nil, TCSSHash_GetHashKey,
					 TCSSRuleEntryHash_ItemHash, TCSSRuleEntryHash_ExtHash, TCSSRuleEntryHash_HashEqual,
					 TCSSHash_HashLock, TCSSHash_HashUnlock, &iself->fRuleEntries[0]);
	THash_Initialize(&iself->fSelHash, SLIM_CONFIG_CSS_HASHSIZE_SEL, SLIM_OFFSETOF(TCSSRuleSel, fHashNext),
					 (slim_opaque)&iself->fVarBag, slim_nil, TCSSHash_GetHashKey,
					 TCSSRuleSelHash_ItemHash, TCSSRuleSelHash_ExtHash, TCSSRuleSelHash_HashEqual,
					 TCSSHash_HashLock, TCSSHash_HashUnlock, &iself->fRuleSels[0]);
	THash_Initialize(&iself->fValueHash, SLIM_CONFIG_CSS_HASHSIZE_VALUE, SLIM_OFFSETOF(TCSSRuleValue, fHashNext),
					 (slim_opaque)&iself->fVarBag, slim_nil, TCSSHash_GetHashKey,
					 TCSSRuleValueHash_ItemHash, TCSSRuleValueHash_ExtHash, TCSSRuleValueHash_HashEqual,
					 TCSSHash_HashLock, TCSSHash_HashUnlock, &iself->fRuleValues[0]);
	THash_Initialize(&iself->fLookUpHash, SLIM_CONFIG_CSS_HASHSIZE_LOOKUP, SLIM_OFFSETOF(TCSSStyleEntry, fHashNext),
					 (slim_opaque)&iself->fVarBag, (slim_opaque)&iself->fVarBag, TCSSHash_GetHashKey,
					 TCSSLookUpHash_ItemHash, TCSSLookUpHash_ExtHash, TCSSLookUpHash_HashEqual,
					 TCSSHash_HashLock, TCSSHash_HashUnlock, &iself->fLookUpEntries[0]);

#ifdef SLIM_CONFIG_CSS_LEVEL_3
	result = TI18NPatternInfo_Initialize(&iself->fPattern, SLIM_CONFIG_CSS_PATTERN_INITIAL_BUFFERLEN);
	if (!result) {
		goto memory_error;
	}
	iself->fMaxContainsValueLen = SLIM_CONFIG_CSS_PATTERN_INITIAL_BUFFERLEN;
#endif

	return slim_true;

memory_error:
	if (iself->fCascade != slim_nil) {
		slim_handle_free(iself->fCascade);
	}
	if (iself->fCascadeForCache != slim_nil) {
		slim_handle_free(iself->fCascadeForCache);
	}
	if (iself->fNextIndexTable != slim_nil) {
		slim_handle_free(iself->fNextIndexTable);
	}
	if (iself->fNextIndexTableForCache != slim_nil) {
		slim_handle_free(iself->fNextIndexTableForCache);
	}
	if (iself->fItemSortingBuf[0] != slim_nil) {
		slim_handle_free(iself->fItemSortingBuf[0]);
	}
	if (iself->fItemSortingBuf[1] != slim_nil) {
		slim_handle_free(iself->fItemSortingBuf[1]);
	}
	TCSSDictVarBag_Finalize(&iself->fVarBag);
	SLIM_FROM_POP();
	return slim_false;
}

void
TCSSDict_Finalize(TCSSDict *iself)
{
	SLIM_ENTER(TCSSDict_Finalize);

	SLIM_ASSERT(iself->fCascade != slim_nil);
	slim_handle_free(iself->fCascade);
	slim_handle_free(iself->fCascadeForCache);
	slim_handle_free(iself->fNextIndexTable);
	slim_handle_free(iself->fNextIndexTableForCache);
	slim_handle_free(iself->fItemSortingBuf[0]);
	slim_handle_free(iself->fItemSortingBuf[1]);

	if (iself->fToken != slim_nil) {
		slim_vhandle_free(iself->fToken);
	}
	TCSSDict_DeleteResource(iself, iself->fResource);
	TCSSDictVarBag_Finalize(&iself->fVarBag);
	THash_Finalize(&iself->fRuleHash);
	THash_Finalize(&iself->fSelHash);
	THash_Finalize(&iself->fValueHash);
	THash_Finalize(&iself->fLookUpHash);

#ifdef SLIM_CONFIG_CSS_LEVEL_3
	TI18NPatternInfo_Finalize(&iself->fPattern);
#endif
}

void
TCSSDict_Restart(TCSSDict *iself)
{
	TCSSRuleSel *sel;
	TCSSRuleDeclList *decl_list;
	TCSSRuleDecl *decl;
	slim_pix pix, pix2, pix3, next_pix;
	slim_int i;

	SLIM_ENTER(TCSSDict_Restart);

	/* keep class, resources and dummy entry pix */

	if (iself->fToken)
		slim_vhandle_free(iself->fToken);
	iself->fToken = slim_nil;
	iself->fTokenLen = 0;
	for (i = 0; i < SLIM_CONFIG_CSS_HASHSIZE_LOOKUP; i++) {
		for (;;) {
			pix = (slim_pix)iself->fLookUpEntries[i];
			if (pix == slim_pix_nil)
				break;
			TCSSHash_Remove(&iself->fLookUpHash, pix);
			TCSSDict_Remove(iself, pix);
		}
	}
	for (i = 0; i < SLIM_CONFIG_CSS_HASHSIZE_VALUE; i++) {
		for (;;) {
			pix = (slim_pix)iself->fRuleValues[i];
			if (pix == slim_pix_nil)
				break;
			TCSSHash_Remove(&iself->fValueHash, pix);
			TCSSDict_Remove(iself, pix);
		}
	}
	for (i = 0; i < SLIM_CONFIG_CSS_HASHSIZE_SEL; i++) {
		for (;;) {
			pix = (slim_pix)iself->fRuleSels[i];
			if (pix == slim_pix_nil)
				break;
			sel = TCSSDict_LocateItem(iself, pix);
			TCSSDict_DeletePrecSel(iself, sel->fPrecSel);
			pix2 = sel->fDeclList;
			while (pix2 != slim_pix_nil) {
				decl_list = TCSSDict_LocateItem(iself, pix2);
				if (decl_list->fEquivDeclList == slim_pix_nil) {
					/* remove shared declarations just only once */
					pix3 = decl_list->fFirstDecl;
					while (pix3 != slim_pix_nil) {
						decl = TCSSDict_LocateItem(iself, pix3);
						if ((iself->fParser->fClass->fFlag & SLIM_CSS_FLAG_DONOT_SHARE_RULE_VALUE) &&
							!TCSSRuleDecl_IsShorthandDefault(decl)) {
							TCSSDict_DeleteValue(iself, decl->fValue);
						}
						next_pix = decl->fNextDecl;
						TCSSDict_UnlocateItem(iself, pix3);
						TCSSDict_Remove(iself, pix3);
						pix3 = next_pix;
					}
				}
				next_pix = decl_list->fNextDeclList;
				TCSSDict_UnlocateItem(iself, pix2);
				TCSSDict_Remove(iself, pix2);
				pix2 = next_pix;
			}
			TCSSDict_UnlocateItem(iself, pix);
			TCSSHash_Remove(&iself->fSelHash, pix);
			TCSSDict_Remove(iself, pix);
		}
	}
	for (i = 0; i < SLIM_CONFIG_CSS_HASHSIZE_RULE; i++) {
		for (;;) {
			pix = (slim_pix)iself->fRuleEntries[i];
			if (pix == slim_pix_nil)
				break;
			TCSSHash_Remove(&iself->fRuleHash, pix);
			TCSSDict_Remove(iself, pix);
		}
	}
	TCSSDict_DeleteResource(iself, iself->fResource);
	iself->fResource = slim_pix_nil;
}

void
TCSSDict_DeleteEntry(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleEntry *p;
	slim_pix next;

	SLIM_ENTER(TCSSDict_DeleteEntry);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		TCSSDict_DeleteSel(iself, p->fSel);
		next =  (slim_pix)p->fHashNext;
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void
TCSSDict_DeleteSel(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleSel *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeleteSel);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		TCSSDict_DeletePrecSel(iself, p->fPrecSel);
		TCSSDict_DeleteDeclList(iself, p->fDeclList);
		next = p->fNextSel;
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void
TCSSDict_DeletePrecSel(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRulePrecSel *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeletePrecSel);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		TCSSDict_DeletePrecSelInfo(iself, p->fPrecSelInfo);
		next = p->fNextPrecSel;
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void
TCSSDict_DeletePrecSelInfo(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRulePrecSelInfo *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeletePrecSelInfo);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		next = p->fNextPrecSelInfo;
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void
TCSSDict_DeleteValue(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleValue *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeleteValue);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		next = (slim_pix)p->fHashNext;
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void TCSSDict_ReduceValueCounter(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleValue *p;

	SLIM_ENTER(TCSSDict_ReduceValueCounter);
	if (in_pix != slim_pix_nil) {
		p = TCSSDict_LocateItem(iself, in_pix);
		p->fCounter--;
		if (p->fCounter == 0) {
			TCSSDict_UnlocateItem(iself, in_pix);
			if (!(iself->fParser->fClass->fFlag & SLIM_CSS_FLAG_DONOT_SHARE_RULE_VALUE)) {
				TCSSHash_Remove(&iself->fValueHash, in_pix);
			}
			TCSSDict_Remove(iself, in_pix);
		} else {
			TCSSDict_UnlocateItem(iself, in_pix);
		}
	}
}

void
TCSSDict_DeleteDecl(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleDecl *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeleteDecl);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		next = p->fNextDecl;
		if (!TCSSRuleDecl_IsShorthandDefault(p)) {
			TCSSDict_ReduceValueCounter(iself, p->fValue);
		}
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void
TCSSDict_DeleteDeclList(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleDeclList *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeleteDeclList);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		TCSSDict_DeleteDecl(iself, p->fFirstDecl);
		next = p->fNextDeclList;
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

void
TCSSDict_DeleteResource(TCSSDict *iself, slim_pix in_pix)
{
	TCSSRuleResource *p;
	slim_pix next;
	
	SLIM_ENTER(TCSSDict_DeleteResource);
	while (in_pix) {
		p = TCSSDict_LocateItem(iself, in_pix);
		next = p->fNextResource;
		TCSSRuleResource_Tidy(p, slim_false);
		TCSSDict_UnlocateItem(iself, in_pix);
		TCSSDict_Remove(iself, in_pix);
		in_pix = next;
	}
}

slim_handle
TCSSDict_NewResHandle(TCSSDict *iself, slim_handle in_handle, slim_int in_type)
{
	slim_pix pix;
	TCSSRuleResource *res;
	pix = TCSSDict_NewResource(iself);
	if (!pix) {
		if (in_type == SLIM_CSS_RESOURCE_STRING) {
			TFixedString_Delete((TFixedString)in_handle);
		} else {
			TURLString_Delete((TURLString)in_handle);
		}
		return slim_nil;
	}
	
	res = TCSSDict_LocateItem(iself, pix);
	TCSSRuleResource_Tidy(res, slim_true);
	res->fType = in_type;
	if (in_type == SLIM_CSS_RESOURCE_STRING) {
		res->fResource.fString = (TFixedString)in_handle;
	} else {
		res->fResource.fURL = (TURLString)in_handle;
	}
	res->fNextResource = iself->fResource;
	TCSSDict_UnlocateItem(iself, pix);
	iself->fResource = pix;
	return in_handle;
}


static slim_bool
CSSDict_AddFloatString(TString in_string, TStringFormatCookie *in_cookie, slim_decimal_fixed_point in_num)
{
	slim_int dec, frac, zero_padding;

	dec = SLIM_DECIMAL_FIXED_POINT_INT(in_num);
	frac = SLIM_DECIMAL_FIXED_POINT_FRAC(in_num);
	if (!TString_FormatInt(in_string, in_cookie, dec))
		return slim_false;
	if (frac > 0) {
		if (!TString_FormatChar(in_string, in_cookie, SLIM_C('.')))
			return slim_false;
		zero_padding = SLIM_DECIMAL_FIXED_POINT_FIGURE - slim_format_int(slim_nil, frac);
		while (zero_padding > 0) {	
			if (!TString_FormatChar(in_string, in_cookie, SLIM_C('0')))
				return slim_false;
			zero_padding--;
		}
		if (!TString_FormatInt(in_string, in_cookie, frac))
			return slim_false;
	}
	return slim_true;
}

static void
CSSDict_FormatOpacityFracString(TStringFormatCookie *in_cookie, slim_decimal_fixed_point in_num)
{
	slim_int frac;

	/* This function means that shifting in_cookie->fOffset not to count the number '0' after the decimal point. 
	 * So, the string(TString) is not added newly.
	 */
	frac = SLIM_DECIMAL_FIXED_POINT_FRAC(in_num);
	if (frac > 0) {
		slim_int i, count;
		i = TStringFormatCookie_CurrentLength(in_cookie);
		for (count = 0; count < SLIM_DECIMAL_FIXED_POINT_FIGURE; count++, i--) {
			if (in_cookie->fBuf[i - 1] != SLIM_C('0'))
				break;
		}
		in_cookie->fOffset = i;
		SLIM_ASSERT(in_cookie->fOffset > 2);
	}
}

static slim_bool
CSSDict_AddUnitString(TString in_string, TStringFormatCookie *in_cookie, slim_int in_flag)
{
	slim_char *str;
	slim_int len;

	switch(in_flag & SLIM_STYLE_UNITMASK) {
	case SLIM_STYLE_UNIT_PX: 
		str = SLIM_T("px"); 
		len = 2;
		break;
	case SLIM_STYLE_UNIT_EM: 
		str = SLIM_T("em"); 
		len = 2;
		break;
	case SLIM_STYLE_UNIT_EX: 
		str = SLIM_T("ex"); 
		len = 2;
		break;
	case SLIM_STYLE_UNIT_PT:
	   	str = SLIM_T("pt"); 
		len = 2;
		break;
	case SLIM_STYLE_UNIT_PERCENT: 
		str = SLIM_T("%"); 
		len = 1;
		break;
	default:
	   str = SLIM_T(""); 
		len = 0;
	   break;
	}
	return TString_FormatSS(in_string, in_cookie, str, len);
}

static slim_bool
CSSDict_AddClipString(TString in_string, TStringFormatCookie *in_cookie, TStyleTuple_ClipRect* in_rect)
{
	slim_int i;

	if (!TString_FormatSS(in_string, in_cookie, SLIM_T("rect("), 5))
		return slim_false;
	for(i = 0; i < SLIM_STYLE_EDGES; i++) {
		if (in_rect->fFlags[i] & SLIM_STYLE_CLIPRECT_AUTO) {
			if (!TString_FormatSS(in_string, in_cookie, SLIM_T("auto"), 4))
				return slim_false;
		} else {
			if (in_rect->fFlags[i] & SLIM_STYLE_CLIPRECT_FLOAT) {
				if (!CSSDict_AddFloatString(in_string, in_cookie, in_rect->fEdges[i].uFloat))
					return slim_false;
			} else {
				if (!TString_FormatInt(in_string, in_cookie, in_rect->fEdges[i].uInteger))
					return slim_false;
			}
			if (!CSSDict_AddUnitString(in_string, in_cookie, in_rect->fFlags[i] & SLIM_STYLE_UNITMASK))
				return slim_false;
		}
		if (!TString_FormatCS(in_string, in_cookie, i != SLIM_STYLE_EDGES - 1 ? SLIM_T(", ") : SLIM_T(")")))
			return slim_false;
	}
	return slim_true;
}

static slim_bool
CSSDict_AddTextDecorationString(TString in_string, TStringFormatCookie *inout_cookie, TStyleTuple_Scalar* in_scalar)
{
	slim_int i, flag;
	slim_char *sym;

	flag = in_scalar->u.BitFlag & (SLIM_STYLE_TEXTDECOR_UNDERLINE|SLIM_STYLE_TEXTDECOR_OVERLINE|
		SLIM_STYLE_TEXTDECOR_LINETHROUGH|SLIM_STYLE_TEXTDECOR_BLINK);
	if (flag == SLIM_STYLE_TEXTDECOR_NONE) {
		if (!TString_FormatSS(in_string, inout_cookie, SLIM_T("none"), 4))
			return slim_false;
		return slim_true;
	}
	for(i = 1; i < SLIM_ARRAYSIZE(cSlim_TextDecorationFlag); i++) {
		if (flag & cSlim_TextDecorationFlag[i]) {
			sym = CSSSymValInfo_GetItemName(cSlim_TextDecorationSymId[i]);
			if (!TString_FormatCS(in_string, inout_cookie, sym))
				return slim_false;
			flag &= ~cSlim_TextDecorationFlag[i];
			if (flag == SLIM_STYLE_TEXTDECOR_NONE)
				break;
			if (!TString_FormatChar(in_string, inout_cookie, SLIM_C(' ')))
				return slim_false;
		}
	}
	return slim_true;
}

static slim_bool
CSSDict_AddColorString(TString in_string, TStringFormatCookie *in_cookie, TStyleTuple_Scalar *in_scalar)
{
	slim_int id;
	TColor color;

	SLIM_ASSERT(in_scalar->fType == SLIM_STYLE_TUPLE_COLOR);
	switch (in_scalar->fFlag & SLIM_STYLE_COLORMASK) {
	case SLIM_STYLE_COLOR_HTML:
		id = in_scalar->u.Integer;
		SLIM_ASSERT(id >= 0 && id < SLIM_TKID_HTCL_ENUMS);
		if (!TString_FormatSS(in_string, in_cookie, HTMLColorInfo_GetItemName(id), HTMLColorInfo_GetItemNameLen(id)))
			return slim_false;
		break;
	case SLIM_STYLE_COLOR_SYSTEM:
		id = in_scalar->u.Integer;
		SLIM_ASSERT(id >= 0 && id < SLIM_TKID_CSSSC_ENUMS);
		if (!TString_FormatSS(in_string, in_cookie, CSSSysColorInfo_GetItemName(id), CSSSysColorInfo_GetItemNameLen(id)))
			return slim_false;
		break;
	case SLIM_STYLE_COLOR_SMALLHEX:
#if 0
		color = in_scalar->u.Color;
		SLIM_ASSERT(color != SLIM_COLOR_TRANSPARENT);
		if (!TString_FormatChar(in_string, in_cookie, SLIM_C('#')))
			return slim_false;
		if (!TString_FormatIntX(in_string, in_cookie, SLIM_COLOR_PEEK_RED(color) / 0x11, 16, SLIM_C('0'), 1, slim_false))
			return slim_false;
		if (!TString_FormatIntX(in_string, in_cookie, SLIM_COLOR_PEEK_GREEN(color) / 0x11, 16, SLIM_C('0'), 1, slim_false))
			return slim_false;
		if (!TString_FormatIntX(in_string, in_cookie, SLIM_COLOR_PEEK_BLUE(color) / 0x11, 16, SLIM_C('0'), 1, slim_false))
			return slim_false;
		break;
#endif
	case SLIM_STYLE_COLOR_RGB:
#if 0
		color = in_scalar->u.Color;
		SLIM_ASSERT(color != SLIM_COLOR_TRANSPARENT);
		if (!TString_FormatCS(in_string, in_cookie, SLIM_T("rgb(")))
			return slim_false;
		if (!TString_FormatInt(in_string, in_cookie, SLIM_COLOR_PEEK_RED(color)))
			return slim_false;
		if (!TString_FormatCS(in_string, in_cookie, SLIM_T(", ")))
			return slim_false;
		if (!TString_FormatInt(in_string, in_cookie, SLIM_COLOR_PEEK_GREEN(color)))
			return slim_false;
		if (!TString_FormatCS(in_string, in_cookie, SLIM_T(", ")))
			return slim_false;
		if (!TString_FormatInt(in_string, in_cookie, SLIM_COLOR_PEEK_BLUE(color)))
			return slim_false;
		if (!TString_FormatChar(in_string, in_cookie, SLIM_C(')')))
			return slim_false;
		break;
#endif
	case SLIM_STYLE_COLOR_HEX:
		color = in_scalar->u.Color;
		if (color == SLIM_COLOR_TRANSPARENT) {
			if (!TString_FormatSS(in_string, in_cookie, SLIM_T("transparent"), 11))
				return slim_false;
		} else {
			if (!TString_FormatChar(in_string, in_cookie, SLIM_C('#')))
				return slim_false;
			if (!TString_FormatIntX(in_string, in_cookie, SLIM_COLOR_PEEK_RED(color), 16, SLIM_C('0'), 2, slim_false))
				return slim_false;
			if (!TString_FormatIntX(in_string, in_cookie, SLIM_COLOR_PEEK_GREEN(color), 16, SLIM_C('0'), 2, slim_false))
				return slim_false;
			if (!TString_FormatIntX(in_string, in_cookie, SLIM_COLOR_PEEK_BLUE(color), 16, SLIM_C('0'), 2, slim_false))
				return slim_false;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	return slim_true;
}

slim_bool
CSSDict_AddTupleString(TString in_string, TStringFormatCookie *in_cookie, TStyleTuple *in_tuple,
					   slim_bool in_quirks_fontsize)
{
	slim_int e, len;
	slim_char *ch;

	e = in_tuple->uObject.fEnum;
	if (e == SLIM_STYLE_ENUM_ANON
		&& in_tuple->uObject.fName == SLIM_STYLE_NAME_FONT_SIZE
		&& (in_tuple->uObject.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PX
		&& in_tuple->uScalar.u.Integer < 0) {
		switch (in_tuple->uScalar.u.Integer) {
		case SLIM_FONT_SIZE_XXSMALL:
			if (in_quirks_fontsize) {
				return slim_true;	/* Ugh!: */
			} else {
				e = SLIM_STYLE_ENUM_XX_SMALL;
			}
			break;
		case SLIM_FONT_SIZE_XSMALL:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_XX_SMALL;
			} else {
				e = SLIM_STYLE_ENUM_X_SMALL;
			}
			break;
		case SLIM_FONT_SIZE_SMALL:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_X_SMALL;
			} else {
				e = SLIM_STYLE_ENUM_SMALL;
			}
			break;
		case SLIM_FONT_SIZE_MEDIUM:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_SMALL;
			} else {
				e = SLIM_STYLE_ENUM_MEDIUM;
			}
			break;
		case SLIM_FONT_SIZE_LARGE:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_MEDIUM;
			} else {
				e = SLIM_STYLE_ENUM_LARGE;
			}
			break;
		case SLIM_FONT_SIZE_XLARGE:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_LARGE;
			} else {
				e = SLIM_STYLE_ENUM_X_LARGE;
			}
			break;
		case SLIM_FONT_SIZE_XXLARGE:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_X_LARGE;
			} else {
				e = SLIM_STYLE_ENUM_XX_LARGE;
			}
			break;
		case SLIM_FONT_SIZE_XXXLARGE:
			if (in_quirks_fontsize) {
				e = SLIM_STYLE_ENUM_XX_LARGE;
			} else {
				return slim_true;	/* Ugh!: */
			}
			break;
		default:
			return slim_true;	/* Ugh!: */
		}
	}

	if (e != SLIM_STYLE_ENUM_ANON) {
		len = CSSDict_StyleEnumNameLen(e, &ch);
		if (!TString_FormatSS(in_string, in_cookie, ch, len))
			return slim_false;
	} else {
		switch (in_tuple->uObject.fType) {
		case SLIM_STYLE_TUPLE_INTEGER:
			if (!TString_FormatInt(in_string, in_cookie, in_tuple->uScalar.u.Integer))
				return slim_false;
			if (!CSSDict_AddUnitString(in_string, in_cookie, in_tuple->uScalar.fFlag))
				return slim_false;
			break;
		case SLIM_STYLE_TUPLE_FLOAT:
			if (!CSSDict_AddFloatString(in_string, in_cookie, in_tuple->uScalar.u.Float))
				return slim_false;
			if (in_tuple->uObject.fName == SLIM_STYLE_NAME_OPACITY) {
				CSSDict_FormatOpacityFracString(in_cookie, in_tuple->uScalar.u.Float);
				break;
			}
			if (!CSSDict_AddUnitString(in_string, in_cookie, in_tuple->uScalar.fFlag))
				return slim_false;
			break;
		case SLIM_STYLE_TUPLE_BITFLAG:
			SLIM_ASSERT(in_tuple->uObject.fName == SLIM_STYLE_NAME_TEXT_DECORATION);
			if (!CSSDict_AddTextDecorationString(in_string, in_cookie, &in_tuple->uScalar))
				return slim_false;
			break;
		case SLIM_STYLE_TUPLE_PIX:
			/* Ugh!: */
			SLIM_ASSERT(slim_false);
			break;
		case SLIM_STYLE_TUPLE_COLOR:
			if (!CSSDict_AddColorString(in_string, in_cookie, &in_tuple->uScalar))
				return slim_false;
			break;
		case SLIM_STYLE_TUPLE_STRING:
			if (in_tuple->uPointer.u.String &&
				!TString_FormatFS(in_string, in_cookie, in_tuple->uPointer.u.String))
				return slim_false;
			break;
		case SLIM_STYLE_TUPLE_URL:
			if (!TString_FormatSS(in_string, in_cookie, SLIM_T("url("), 4))
				return slim_false;
			if (in_tuple->uPointer.u.URL &&
				!TString_FormatFS(in_string, in_cookie, in_tuple->uPointer.u.URL))
				return slim_false;
			if (!TString_FormatChar(in_string, in_cookie, SLIM_C(')')))
				return slim_false;
			break;
		case SLIM_STYLE_TUPLE_SCALARPAIR:
			if (in_tuple->uScalarPair.fFlagX & SLIM_STYLE_SCALARPAIR_FLOAT) {
				if (!CSSDict_AddFloatString(in_string, in_cookie, in_tuple->uScalarPair.fX.uFloat))
					return slim_false;
				if (!CSSDict_AddUnitString(in_string, in_cookie, in_tuple->uScalarPair.fFlagX))
					return slim_false;
			} else {
				if (!TString_FormatInt(in_string, in_cookie, in_tuple->uScalarPair.fX.uInteger))
					return slim_false;
				if (!CSSDict_AddUnitString(in_string, in_cookie, in_tuple->uScalarPair.fFlagX))
					return slim_false;
			}
			if (!TString_FormatChar(in_string, in_cookie, SLIM_C(' ')))
				return slim_false;
			if (in_tuple->uScalarPair.fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) {
				if (!CSSDict_AddFloatString(in_string, in_cookie, in_tuple->uScalarPair.fY.uFloat))
					return slim_false;
				if (!CSSDict_AddUnitString(in_string, in_cookie, in_tuple->uScalarPair.fFlagY))
					return slim_false;
			} else {
				if (!TString_FormatInt(in_string, in_cookie, in_tuple->uScalarPair.fY.uInteger))
					return slim_false;
				if (!CSSDict_AddUnitString(in_string, in_cookie, in_tuple->uScalarPair.fFlagY))
					return slim_false;
			}
			break;
		case SLIM_STYLE_TUPLE_CLIPRECT:
			if (!CSSDict_AddClipString(in_string, in_cookie, &in_tuple->uClipRect))
				return slim_false;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	return slim_true;
}

static TString
TCSSDict_MakeSingleValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int in_prop_id, slim_int *out_len)
{
	TCSSRuleValue *value;
	TString result;
	TStringFormatCookie cookie;
	TCSSStyleCascadeItem *item;
	TStyleTuple *tuple;
	slim_int i, len;
	slim_bool quirks_fontsize, found;

	*out_len = 0;
	result = String_NewSS(slim_nil, 0);
	if (result == slim_nil)
		return slim_nil;
	if (in_cascade == slim_nil)
		return result;
	TString_ContinueFormat(result, &cookie, 0);

	quirks_fontsize = TCSSParser_HTMLQuirksMode(self->fParser) &&
		!(self->fParser->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE);
	found = slim_false;
	for (i = 0; i < in_cascade->fItems; i++) {
		item = &in_cascade->fItem[i];
		if (item->fValuePix != slim_pix_nil) {
			value = TCSSDict_LockItem(self, item->fValuePix);
			tuple = &value->fTuple;
			if (cSlim_StyleNameToTKID[tuple->uObject.fName] == in_prop_id) {
				if (!CSSDict_AddTupleString(result, &cookie, tuple, quirks_fontsize))
					goto error;
				found = slim_true;
			}
			TCSSDict_UnlockItem(self, item->fValuePix);
		}
		if (found)
			break;
	}
	len = TString_EndFormat(result, &cookie);
	*out_len = len;
	return result;

error:
	TCSSDict_UnlockItem(self, item->fValuePix);
	TString_EndFormat(result, &cookie);
	TString_Delete(result);
	return slim_nil;
}

static TString
CSSDict_ConcatString(TString *in_array, slim_int *in_len_array, slim_int in_array_len, slim_char *in_delim, slim_int *out_len)
{
	slim_int i, delim, len;
	slim_bool append;
	TString result;
	TStringFormatCookie cookie;

	*out_len = 0;
	result = String_NewSS(slim_nil, 0);
	if (!result)
		return slim_nil;
	if (in_array_len == 0)
		return result;
	TString_ContinueFormat(result, &cookie, 0);

	append = slim_false;
	for(i = 0; i < in_array_len; i++) {
		if (in_array[i] && in_len_array[i] > 0) {
			if (append) {
				delim = (in_delim) ? in_delim[i] : SLIM_C(' ');
				if (!TString_FormatChar(result, &cookie, delim)) {
					goto memory_error;
				}
			}
			if (!TString_FormatSS(result, &cookie, TString_Lock(in_array[i]), in_len_array[i])) {
				TString_Unlock(in_array[i]);
				goto memory_error;
			}
			TString_Unlock(in_array[i]);
			append = slim_true;
		}
	}
	len = TString_EndFormat(result, &cookie);
	*out_len = len;
	return result;

memory_error:
	TString_EndFormat(result, &cookie);
	TString_Delete(result);
	return slim_nil;
}

static TString
TCSSDist_MakeEdgePropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int in_top_id, slim_int in_right_id,
	slim_int in_bottom_id, slim_int in_left_id, slim_int *out_len)
{
	TString result, str[4];
	slim_int slen[4];
	slim_int i, len;

	result = slim_nil;
	str[0] = str[1] = str[2] = str[3] = slim_nil;
	/* omit zero clear for slen[] */
	str[0] = TCSSDict_MakeSingleValueString(self, in_cascade, in_top_id, &slen[0]);
	if (str[0] == slim_nil)
		goto memory_error;
	str[1] = TCSSDict_MakeSingleValueString(self, in_cascade, in_right_id, &slen[1]);
	if (str[1] == slim_nil)
		goto memory_error;
	str[2] = TCSSDict_MakeSingleValueString(self, in_cascade, in_bottom_id, &slen[2]);
	if (str[2] == slim_nil)
		goto memory_error;
	str[3] = TCSSDict_MakeSingleValueString(self, in_cascade, in_left_id, &slen[3]);
	if (str[3] == slim_nil)
		goto memory_error;
	len = SLIM_ARRAYSIZE(str);
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (slen[i] == 0) {
			/* empty string */
			len = 0;
			break;
		}
	}
	if (len > 0) {
		len = 4;
		if (TString_EqualTS(str[1], str[3])) {
			len = 3;
			if (TString_EqualTS(str[0], str[2])) {
				len = 2;
				if (TString_EqualTS(str[0], str[1])) {
					len = 1;
				}
			}
		}
	}
	result = CSSDict_ConcatString(&str[0], &slen[0], len, slim_nil, out_len);
memory_error:
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (str[i] != slim_nil) {
			TString_Delete(str[i]);
		}
	}
	if (!result && out_len) {
		*out_len = 0;
	}
	return result;
}

static TString
TCSSDict_MakePropValueString3(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int in_id0, slim_int in_id1, slim_int in_id2, slim_int *out_len)
{
	TString result, str[3];
	slim_int slen[3];
	slim_int i;

	result = slim_nil;
	str[0] = str[1] = str[2] = slim_nil;
	/* omit zero clear for slen[] */
	str[0] = TCSSDict_MakeSingleValueString(self, in_cascade, in_id0, &slen[0]);
	if (str[0] == slim_nil)
		goto memory_error;
	str[1] = TCSSDict_MakeSingleValueString(self, in_cascade, in_id1, &slen[1]);
	if (str[1] == slim_nil)
		goto memory_error;
	str[2] = TCSSDict_MakeSingleValueString(self, in_cascade, in_id2, &slen[2]);
	if (str[2] == slim_nil)
		goto memory_error;
	result = CSSDict_ConcatString(&str[0], &slen[0], SLIM_ARRAYSIZE(str), slim_nil, out_len);
memory_error:
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (str[i] != slim_nil) {
			TString_Delete(str[i]);
		}
	}
	if (!result && out_len) {
		*out_len = 0;
	}
	return result;
}

static TString
TCSSDict_MakeBackgroundPropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int *out_len)
{
	TString result, str[5];
	slim_int slen[5];
	slim_int i;

	result = slim_nil;
	str[0] = str[1] = str[2] = str[3] = str[4] = slim_nil;
	/* omit zero clear for slen[] */
	str[0] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_background_color, &slen[0]);
	if (str[0] == slim_nil)
		goto memory_error;
	str[1] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_background_image, &slen[1]);
	if (str[1] == slim_nil)
		goto memory_error;
	str[2] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_background_repeat, &slen[2]);
	if (str[2] == slim_nil)
		goto memory_error;
	str[3] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_background_attachment, &slen[3]);
	if (str[3] == slim_nil)
		goto memory_error;
	str[4] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_background_position, &slen[4]);
	if (str[4] == slim_nil)
		goto memory_error;
	result = CSSDict_ConcatString(&str[0], &slen[0], SLIM_ARRAYSIZE(str), slim_nil, out_len);
memory_error:
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (str[i] != slim_nil) {
			TString_Delete(str[i]);
		}
	}
	if (!result && out_len) {
		*out_len = 0;
	}
	return result;
}

static TString
TCSSDict_MakeFontPropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int *out_len)
{
	TString result, str[6];
	slim_int slen[6];
	slim_int i, len;

	result = slim_nil;
	str[0] = str[1] = str[2] = str[3] = str[4] = str[5] = slim_nil;
	/* omit zero clear for slen[] */
	str[3] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_font_size, &slen[3]);
	if (str[3] == slim_nil)
		goto memory_error;
	str[5] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_font_family, &slen[5]);
	if (str[5] == slim_nil)
		goto memory_error;
	if (slen[3] == 0 || slen[5] == 0) {
		len = 0; /* empty string */
	} else {
		str[0] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_font_style, &slen[0]);
		if (str[0] == slim_nil)
			goto memory_error;
		str[1] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_font_variant, &slen[1]);
		if (str[1] == slim_nil)
			goto memory_error;
		str[2] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_font_weight, &slen[2]);
		if (str[2] == slim_nil)
			goto memory_error;
		str[4] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_line_height, &slen[4]);
		if (str[4] == slim_nil)
			goto memory_error;
		len = SLIM_ARRAYSIZE(str);
	}
	result = CSSDict_ConcatString(&str[0], &slen[0], len, SLIM_T("    / "), out_len);
memory_error:
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (str[i] != slim_nil) {
			TString_Delete(str[i]);
		}
	}
	if (!result && out_len) {
		*out_len = 0;
	}
	return result;
}

static TString
TCSSDict_MakeOverflowPropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int *out_len)
{
	TString result, str[2];
	slim_int slen[2];
	slim_int len, i;

	result = slim_nil;
	str[0] = str[1] = slim_nil;
	str[0] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_overflow_x, &slen[0]);
	if (!str[0])
		goto memory_error;
	str[1] = TCSSDict_MakeSingleValueString(self, in_cascade, SLIM_TKID_CSSP_overflow_y, &slen[1]);
	if (!str[1])
		goto memory_error;
	len = SLIM_ARRAYSIZE(str);
	for(i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (slen[i] == 0) {
			/* empty string */
			len = 0;
			break;
		}
	}
	if (len > 0) {
		if (TString_EqualTS(str[0], str[1]))
			len = 1;
	}
	result = CSSDict_ConcatString(&str[0], &slen[0], len, slim_nil, out_len);
memory_error:
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (str[i] != slim_nil) {
			TString_Delete(str[i]);
		}
	}
	return result;
}

#define TCSSDict_MakeBorderTopPropValueString(self, entry, out_len) \
		(TCSSDict_MakePropValueString3((self), (in_cascade), SLIM_TKID_CSSP_border_top_width, \
		SLIM_TKID_CSSP_border_top_style, SLIM_TKID_CSSP_border_top_color, (out_len)))
#define TCSSDict_MakeBorderRightPropValueString(self, entry, out_len) \
		(TCSSDict_MakePropValueString3((self), (in_cascade), SLIM_TKID_CSSP_border_right_width, \
		SLIM_TKID_CSSP_border_right_style, SLIM_TKID_CSSP_border_right_color, (out_len)))
#define TCSSDict_MakeBorderBottomPropValueString(self, entry, out_len) \
		(TCSSDict_MakePropValueString3((self), (in_cascade), SLIM_TKID_CSSP_border_bottom_width, \
		SLIM_TKID_CSSP_border_bottom_style, SLIM_TKID_CSSP_border_bottom_color, (out_len)))
#define TCSSDict_MakeBorderLeftPropValueString(self, entry, out_len) \
		(TCSSDict_MakePropValueString3((self), (in_cascade), SLIM_TKID_CSSP_border_left_width, \
		SLIM_TKID_CSSP_border_left_style, SLIM_TKID_CSSP_border_left_color, (out_len)))

static TString
TCSSDict_MakeBorderPropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int *out_len)
{
	TString result, str[4];
	slim_int slen[4];
	slim_int i, len;

	result = slim_nil;
	str[0] = str[1] = str[2] = str[3] = slim_nil;
	/* omit zero clear for slen */
	str[0] = TCSSDict_MakeBorderTopPropValueString(self, in_cascade, &slen[0]);
	if (str[0] == slim_nil)
		goto memory_error;
	str[1] = TCSSDict_MakeBorderRightPropValueString(self, in_cascade, &slen[1]);
	if (str[1] == slim_nil)
		goto memory_error;
	str[2] = TCSSDict_MakeBorderBottomPropValueString(self, in_cascade, &slen[2]);
	if (str[2] == slim_nil)
		goto memory_error;
	str[3] = TCSSDict_MakeBorderLeftPropValueString(self, in_cascadey, &slen[3]);
	if (str[3] == slim_nil)
		goto memory_error;
	len = 1;
	for (i = 1; i < SLIM_ARRAYSIZE(str); i++) {
		if (!TString_EqualTS(str[0], str[i])) {
			len = 0;
			break;
		}
	}
	result = CSSDict_ConcatString(&str[0], &slen[0], len, slim_nil, out_len);
memory_error:
	for (i = 0; i < SLIM_ARRAYSIZE(str); i++) {
		if (str[i] != slim_nil) {
			TString_Delete(str[i]);
		}
	}
	return result;
}

TString
TCSSDict_MakePropValueString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int in_prop_id, slim_int *out_len)
{
	switch(in_prop_id) {
	case SLIM_TKID_CSSP_background:
		return TCSSDict_MakeBackgroundPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_border:
		return TCSSDict_MakeBorderPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_border_bottom:
		return TCSSDict_MakeBorderBottomPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_border_left:
		return TCSSDict_MakeBorderLeftPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_border_right:
		return TCSSDict_MakeBorderRightPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_border_top:
		return TCSSDict_MakeBorderTopPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_border_color:
		return TCSSDist_MakeEdgePropValueString(self, in_cascade, SLIM_TKID_CSSP_border_top_color,
			SLIM_TKID_CSSP_border_right_color, SLIM_TKID_CSSP_border_bottom_color, SLIM_TKID_CSSP_border_left_color, out_len);
	case SLIM_TKID_CSSP_border_style:
		return TCSSDist_MakeEdgePropValueString(self, in_cascade, SLIM_TKID_CSSP_border_top_style,
			SLIM_TKID_CSSP_border_right_style, SLIM_TKID_CSSP_border_bottom_style, SLIM_TKID_CSSP_border_left_style, out_len);
	case SLIM_TKID_CSSP_border_width:
		return TCSSDist_MakeEdgePropValueString(self, in_cascade, SLIM_TKID_CSSP_border_top_width,
			SLIM_TKID_CSSP_border_right_width, SLIM_TKID_CSSP_border_bottom_width, SLIM_TKID_CSSP_border_left_width, out_len);
	case SLIM_TKID_CSSP_font:
		return TCSSDict_MakeFontPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_list_style:
		return TCSSDict_MakePropValueString3(self, in_cascade, SLIM_TKID_CSSP_list_style_type,
			SLIM_TKID_CSSP_list_style_position, SLIM_TKID_CSSP_list_style_image, out_len);
	case SLIM_TKID_CSSP_margin:
		return TCSSDist_MakeEdgePropValueString(self, in_cascade, SLIM_TKID_CSSP_margin_top,
			SLIM_TKID_CSSP_margin_right, SLIM_TKID_CSSP_margin_bottom, SLIM_TKID_CSSP_margin_left, out_len);
	case SLIM_TKID_CSSP_overflow:
		return TCSSDict_MakeOverflowPropValueString(self, in_cascade, out_len);
	case SLIM_TKID_CSSP_padding:
		return TCSSDist_MakeEdgePropValueString(self, in_cascade, SLIM_TKID_CSSP_padding_top,
			SLIM_TKID_CSSP_padding_right, SLIM_TKID_CSSP_padding_bottom, SLIM_TKID_CSSP_padding_left, out_len);
	case SLIM_TKID_CSSP_outline:
		return TCSSDict_MakePropValueString3(self, in_cascade, SLIM_TKID_CSSP_outline_color,
			SLIM_TKID_CSSP_outline_style, SLIM_TKID_CSSP_outline_width, out_len);
	default:
		break;
	}
	return TCSSDict_MakeSingleValueString(self, in_cascade, in_prop_id, out_len);
}

TString
TCSSDict_MakeStyleCascadeString(TCSSDict *self, TCSSStyleCascade *in_cascade, slim_int *out_len)
{
	TCSSRuleValue *value;
	TString result;
	TStringFormatCookie cookie;
	TCSSStyleCascadeItem *item;
	slim_int i, len;
	slim_bool quirks_fontsize;

	*out_len = 0;
	result = String_NewSS(slim_nil, 0);
	if (result == slim_nil)
		return slim_nil;
	if (in_cascade == slim_nil)
		return result;
	TString_ContinueFormat(result, &cookie, 0);

	quirks_fontsize = TCSSParser_HTMLQuirksMode(self->fParser) &&
		!(self->fParser->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE);
	for (i = 0; i < in_cascade->fItems; i++) {
		item = &in_cascade->fItem[i];
		if (item->fValuePix != slim_pix_nil) {
			TStyleTuple *tuple;
			value = TCSSDict_LockItem(self, item->fValuePix);
			tuple = &value->fTuple;
			/* tuple name */
			if (!TString_FormatSS(result, &cookie, CSSPropInfo_GetItemName(cSlim_StyleNameToTKID[tuple->uObject.fName]), CSSPropInfo_GetItemNameLen(cSlim_StyleNameToTKID[tuple->uObject.fName])))
				goto error;
			if (!TString_FormatSS(result, &cookie, SLIM_T(": "), 2))
				goto error;
			/* tuple value */
			if (!CSSDict_AddTupleString(result, &cookie, tuple, quirks_fontsize))
				goto error;
			if (SLIM_CSS_SPECIFICITY_ISIMPORTANT(item->fSpecificity)) {
				if (!TString_FormatSS(result, &cookie, SLIM_T(" !important"), 11))
					goto error;
			}
			if (!TString_FormatSS(result, &cookie, SLIM_T("; "), 2))
				goto error;
			TCSSDict_UnlockItem(self, item->fValuePix);
		}
	}
	len = TString_EndFormat(result, &cookie);
	*out_len = len;
	return result;

error:
	TCSSDict_UnlockItem(self, item->fValuePix);
	TString_EndFormat(result, &cookie);
	TString_Delete(result);
	return slim_nil;
}

/* debug */
#ifdef SLIM_CONFIG_CSS_DEBUG
void
TCSSDict_DebugDump(TCSSDict *iself, slim_bool in_disp_chain)
{
	slim_int i;
#ifdef STB_PATCHES_177
	if (slim_nil == iself->fPrintfProc) {
		return;
	}
#endif
	SLIM_ENTER(TCSSDict_DebugDump);
	SLIM_CSS_DICT_DP(iself, ("---- Dict ----"));
	SLIM_CSS_DICT_DP(iself, ("  ---- Rule Entry ----"));
	for (i=0; i < SLIM_CONFIG_CSS_HASHSIZE_RULE; i++)
		if (iself->fRuleEntries[i])
			TCSSDict_DebugDumpEntry(iself, (slim_pix)iself->fRuleEntries[i], in_disp_chain);
}

void
TCSSDict_DebugDumpEntry(TCSSDict *iself, slim_pix in_entry, slim_bool in_disp_chain)
{
	TCSSRuleEntry *p;
	
	SLIM_ENTER(TCSSDict_DebugDumpEntry);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Entry ---- (%x)", in_entry));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Entry ----"));
	}
	p = TCSSDict_LocateItem(iself, in_entry);
	if (TCSSDict_IsFS(iself)) {
		if (p->fSelId.fFS == SLIM_CSS_SEL_NAME_ASTER) {
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fFS = *"));
		} else {
			slim_char *s;
			s = TString_Locate(p->fSelId.fFS);
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fFS = %s", s));
			TString_Unlocate(p->fSelId.fFS);
		}
	} else
		if (p->fSelId.fTK == SLIM_CSS_SEL_ID_ASTER) {
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fTK   = *"));
		} else {
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fTK   = %d (%p)", p->fSelId.fTK->fID, p->fSelId.fTK));
		}
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("  fSel         = %x", p->fSel));
		SLIM_CSS_DICT_DP(iself, ("  fHashNext    = %x", (slim_pix)p->fHashNext));
	}
	if (p->fSel)
		TCSSDict_DebugDumpSel(iself, p->fSel, in_disp_chain+1);
	if (p->fHashNext)
		TCSSDict_DebugDumpEntry(iself, (slim_pix)p->fHashNext, in_disp_chain);
	TCSSDict_UnlocateItem(iself, in_entry);
}

void
TCSSDict_DebugDumpSel(TCSSDict *iself, slim_pix in_sel, slim_bool in_disp_chain)
{
	TCSSRuleSel *p;
	
	SLIM_ENTER(TCSSDict_DebugDumpSel);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Selector ---- (%x)", in_sel));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Selector ----"));
	}
	p = TCSSDict_LocateItem(iself, in_sel);
	SLIM_CSS_DICT_DP(iself, ("  fSpecificity    = %08x", p->fSpecificity));
	SLIM_CSS_DICT_DP(iself, ("  fPseudo	        = %08x", p->fPseudo));
	SLIM_CSS_DICT_DP(iself, ("  fPedigree       = %08x", p->fPedigree));
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("  fPrecSel        = %x", p->fPrecSel));
		SLIM_CSS_DICT_DP(iself, ("  fDeclList       = %x", p->fDeclList));
		SLIM_CSS_DICT_DP(iself, ("  fNextSel        = %x", p->fNextSel));
	}
	if (p->fPrecSel)
		TCSSDict_DebugDumpPrecSel(iself, p->fPrecSel, in_disp_chain+1);
	if (p->fDeclList)
		TCSSDict_DebugDumpDeclList(iself, p->fDeclList, in_disp_chain+1, slim_true);
	if (p->fNextSel)
		TCSSDict_DebugDumpSel(iself, p->fNextSel, in_disp_chain);
	TCSSDict_UnlocateItem(iself, in_sel);
}

SLIM_PRIVATE SLIM_ROM slim_char* SLIM_ROM cSlim_prec_sel_combinator_name[SLIM_CSS_COMBINATORS] = {
	SLIM_T("none (descendant)"),
	SLIM_T("+ (sibling)"),
	SLIM_T("> (child)"),
};

void
TCSSDict_DebugDumpPrecSel(TCSSDict *iself, slim_pix in_prec_sel, slim_bool in_disp_chain)
{
	TCSSRulePrecSel *p;
	
	SLIM_ENTER(TCSSDict_DebugDumpPrecSel);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Precise description of Selector ---- (%x)", in_prec_sel));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Precise description of Selector ----"));
	}
	p = TCSSDict_LocateItem(iself, in_prec_sel);
	if (TCSSDict_IsFS(iself)) {
		if (p->fSelId.fFS == SLIM_CSS_SEL_NAME_ASTER) {
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fFS = *"));
		} else {
			slim_char *s;
			s = TString_Locate(p->fSelId.fFS);
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fFS = %s", s));
			TString_Unlocate(p->fSelId.fFS);
		}
	} else {
		if (p->fSelId.fTK == SLIM_CSS_SEL_ID_ASTER) {
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fTK   = *"));
		} else {
			SLIM_CSS_DICT_DP(iself, ("  fSelId.fTK   = %d (%p)", p->fSelId.fTK->fID, p->fSelId.fTK));
		}
	}
	SLIM_CSS_DICT_DP(iself, ("  fCombinator  = %s (%d)", cSlim_prec_sel_combinator_name[p->fCombinator],
							p->fCombinator));
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("  fPrecSelInfo = %x", p->fPrecSelInfo));
		SLIM_CSS_DICT_DP(iself, ("  fNextPrecSel = %x", p->fNextPrecSel));
	}
	if (p->fPrecSelInfo)
		TCSSDict_DebugDumpPrecSelInfo(iself, p->fPrecSelInfo, in_disp_chain+1);
	if (p->fNextPrecSel)
		TCSSDict_DebugDumpPrecSel(iself, p->fNextPrecSel, in_disp_chain);
	TCSSDict_UnlocateItem(iself, in_prec_sel);
}

static slim_char *
CSSDict_DebugPrecSelInfoTypeName(slim_int in_enum)
{
	switch (in_enum) {
	case SLIM_CSS_PRECSEL_NONE:
		return SLIM_T("none");
	case SLIM_CSS_PRECSEL_ID:
		return SLIM_T("#id");
	case SLIM_CSS_PRECSEL_CLASS:
		return SLIM_T(".class");
	case SLIM_CSS_PRECSEL_ATTR:
		return SLIM_T("attr");
	case SLIM_CSS_PRECSEL_ATTR_EQUAL:
		return SLIM_T("attr equal");
	case SLIM_CSS_PRECSEL_ATTR_INCLUDES:
		return SLIM_T("attr include");
	case SLIM_CSS_PRECSEL_ATTR_DASHMATCH:
		return SLIM_T("attr dash match");
	case SLIM_CSS_PRECSEL_PSEUDO:
		return SLIM_T("attr pseudo");
	case SLIM_CSS_PRECSEL_PSEUDO_FUNC:
		return SLIM_T("attr pseudo func");
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	case SLIM_CSS_PRECSEL_ATTR_BEGINS:
		return SLIM_T("attr begins");
	case SLIM_CSS_PRECSEL_ATTR_ENDS:
		return SLIM_T("attr ends");
	case SLIM_CSS_PRECSEL_ATTR_CONTAINS:
		return SLIM_T("attr contains");
#endif
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return SLIM_T("UNKNOWN");
}

void
TCSSDict_DebugDumpPrecSelInfo(TCSSDict *iself, slim_pix in_prec_sel_info, slim_bool in_disp_chain)
{
	TCSSRulePrecSelInfo *p;
	slim_char *s;
	
	SLIM_ENTER(TCSSDict_DebugDumpPrecSelInfo);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Precise description Information of Selector ---- (%x)", in_prec_sel_info));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Precise description Information of Selector ----"));
	}
	p = TCSSDict_LocateItem(iself, in_prec_sel_info);
	if (iself->fToken != slim_nil) {
		s = slim_vhandle_locate(iself->fToken);
	} else {
		s = slim_nil;
	}
	SLIM_CSS_DICT_DP(iself, ("  fType                      = %s", CSSDict_DebugPrecSelInfoTypeName(p->fType)));
	switch (p->fType) {
	case SLIM_CSS_PRECSEL_ID:
		SLIM_ASSERT(s != slim_nil);
		SLIM_CSS_DICT_DP(iself, ("  fVal.fID.fIDStr            = \"%s\"", s + p->fVal.fID.fIDStr.off));
		break;
	case SLIM_CSS_PRECSEL_CLASS:
		SLIM_ASSERT(s != slim_nil);
		SLIM_CSS_DICT_DP(iself, ("  fVal.fClass.fClassStr      = \"%s\"", s + p->fVal.fClass.fClassStr.off));
		break;
	case SLIM_CSS_PRECSEL_ATTR:
		SLIM_ASSERT(s != slim_nil);
		SLIM_CSS_DICT_DP(iself, ("  fVal.fAttr.fAttrStr        = \"%s\"", s + p->fVal.fAttr.fAttrStr.off));
		break;
	case SLIM_CSS_PRECSEL_ATTR_EQUAL:
	case SLIM_CSS_PRECSEL_ATTR_INCLUDES:
	case SLIM_CSS_PRECSEL_ATTR_DASHMATCH:
#ifdef SLIM_CONFIG_CSS_LEVEL_3
	case SLIM_CSS_PRECSEL_ATTR_BEGINS:
	case SLIM_CSS_PRECSEL_ATTR_ENDS:
	case SLIM_CSS_PRECSEL_ATTR_CONTAINS:
#endif
		SLIM_ASSERT(s != slim_nil);
		SLIM_CSS_DICT_DP(iself, ("  fVal.fAttr.fAttrStr        = \"%s\"", s + p->fVal.fAttr.fAttrStr.off));
		SLIM_CSS_DICT_DP(iself, ("  fVal.fAttr.fValStr         = \"%s\"", s + p->fVal.fAttr.fValStr.off));
		break;
	case SLIM_CSS_PRECSEL_PSEUDO:
		SLIM_CSS_DICT_DP_TOKEN(iself, "  fVal.fPseudo.fPseudoId     =", CSSPseudoInfo_GetItemName(p->fVal.fPseudo.fPseudoId->fBase.fID), p->fVal.fPseudo.fPseudoId);
		break;
	case SLIM_CSS_PRECSEL_PSEUDO_FUNC:
		SLIM_ASSERT(s != slim_nil);
		SLIM_CSS_DICT_DP_TOKEN(iself, "  fVal.fPseudoFunc.fPseudoId =", CSSPseudoInfo_GetItemName(p->fVal.fPseudoFunc.fPseudoId->fBase.fID), p->fVal.fPseudoFunc.fPseudoId);
		SLIM_CSS_DICT_DP(iself, ("  fVal.fPseudoFunc.fArgStr   = \"%s\"", s + p->fVal.fPseudoFunc.fArgStr.off));
		break;
	}
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("  fNextPrecSelInfo            = %x", p->fNextPrecSelInfo));
	}
	if (p->fNextPrecSelInfo != slim_pix_nil) {
		TCSSDict_DebugDumpPrecSelInfo(iself, p->fNextPrecSelInfo, in_disp_chain);
	}
	if (iself->fToken != slim_nil) {
		slim_vhandle_unlocate(iself->fToken);
	}
	TCSSDict_UnlocateItem(iself, in_prec_sel_info);
}

SLIM_ROM slim_char* SLIM_ROM cSlim_style_type_name[SLIM_STYLE_TUPLE_TYPES] = {
	SLIM_T("EOL"),
	SLIM_T("ENUM"),
	SLIM_T("INTEGER"),
	SLIM_T("FLOAT"),
	SLIM_T("BITFLAG"),
	SLIM_T("PIX"),
	SLIM_T("COLOR"),
	SLIM_T("STRING"),
	SLIM_T("URL"),
	SLIM_T("SCALARPAIR"),
	SLIM_T("CLIPRECT"),
};

slim_char *
CSSDict_DebugStyleUnitName(slim_int in_unit)
{
	switch (in_unit) {
	case SLIM_STYLE_UNIT_PX:
		return SLIM_T("PX");
	case SLIM_STYLE_UNIT_EM:
		return SLIM_T("EM");
	case SLIM_STYLE_UNIT_EX:
		return SLIM_T("EX");
	case SLIM_STYLE_UNIT_PT:
		return SLIM_T("PT");
	case SLIM_STYLE_UNIT_PERCENT:
		return SLIM_T("%");
	case SLIM_STYLE_UNIT_NONE:
		return SLIM_T("(none)");
	}
	SLIM_ASSERT(slim_false);
	return SLIM_T("(unknown)");
}

SLIM_ROM slim_char* SLIM_ROM cSlim_style_name_name[SLIM_STYLE_NAMES] = {
	SLIM_T("BACKGROUND_ATTACHMENT"),
	SLIM_T("BACKGROUND_COLOR"),
	SLIM_T("BACKGROUND_IMAGE"),
	SLIM_T("BACKGROUND_POSITION"),
	SLIM_T("BACKGROUND_REPEAT"),
	SLIM_T("BORDER_COLLAPSE"),
	SLIM_T("BORDER_SPACING"),
	SLIM_T("BORDER_TOP_COLOR"),
	SLIM_T("BORDER_RIGHT_COLOR"),
	SLIM_T("BORDER_BOTTOM_COLOR"),
	SLIM_T("BORDER_LEFT_COLOR"),
	SLIM_T("BORDER_TOP_STYLE"),
	SLIM_T("BORDER_RIGHT_STYLE"),
	SLIM_T("BORDER_BOTTOM_STYLE"),
	SLIM_T("BORDER_LEFT_STYLE"),
	SLIM_T("BORDER_TOP_WIDTH"),
	SLIM_T("BORDER_RIGHT_WIDTH"),
	SLIM_T("BORDER_BOTTOM_WIDTH"),
	SLIM_T("BORDER_LEFT_WIDTH"),
	SLIM_T("BOTTOM"),
	SLIM_T("BOX_SIZING"),
	SLIM_T("CAPTION_SIDE"),
	SLIM_T("CLEAR"),
	SLIM_T("CLIP"),
	SLIM_T("COLOR"),
	SLIM_T("CONTENT"),
	SLIM_T("COUNTER_INCREMENT"),
	SLIM_T("COUNTER_RESET"),
	SLIM_T("CURSOR"),
	SLIM_T("DIRECTION"),
	SLIM_T("DISPLAY"),
	SLIM_T("EMPTY_CELLS"),
	SLIM_T("FLOAT"),
	SLIM_T("FONT_FAMILY"),
	SLIM_T("FONT_SIZE"),
	SLIM_T("FONT_SIZE_ADJUST"),
	SLIM_T("FONT_STRETCH"),
	SLIM_T("FONT_STYLE"),
	SLIM_T("FONT_VARIANT"),
	SLIM_T("FONT_WEIGHT"),
	SLIM_T("FONT_HEIGHT"),
	SLIM_T("HEIGHT"),
	SLIM_T("LEFT"),
	SLIM_T("LETTER_SPACING"),
	SLIM_T("LINE_HEIGHT"),
	SLIM_T("LIST_STYLE_IMAGE"),
	SLIM_T("LIST_STYLE_POSITION"),
	SLIM_T("LIST_STYLE_TYPE"),
	SLIM_T("MARGIN_TOP"),
	SLIM_T("MARGIN_RIGHT"),
	SLIM_T("MARGIN_BOTTOM"),
	SLIM_T("MARGIN_LEFT"),
	SLIM_T("MARKER_OFFSET"),
	SLIM_T("MARQUEE_DIRECTION"),
	SLIM_T("MARQUEE_PLAY_COUNT"),
	SLIM_T("MARQUEE_SPEED"),
	SLIM_T("MARQUEE_STYLE"),
	SLIM_T("MAX_HEIGHT"),
	SLIM_T("MAX_WIDTH"),
	SLIM_T("MIN_HEIGHT"),
	SLIM_T("MIN_WIDTH"),
	SLIM_T("OPACITY"),
	SLIM_T("OUTLINE_COLOR"),
	SLIM_T("OUTLINE_STYLE"),
	SLIM_T("OUTLINE_WIDTH"),
	SLIM_T("OUTLINE_OFFSET"),
	SLIM_T("OVERFLOW_STYLE"),
	SLIM_T("OVERFLOW_X"),
	SLIM_T("OVERFLOW_Y"),
	SLIM_T("PADDING_TOP"),
	SLIM_T("PADDING_RIGHT"),
	SLIM_T("PADDING_BOTTOM"),
	SLIM_T("PADDING_LEFT"),
	SLIM_T("POSITION"),
	SLIM_T("QUOTES"),
	SLIM_T("RIGHT"),
	SLIM_T("TABLE_LAYOUT"),
	SLIM_T("TEXT_ALIGN"),
	SLIM_T("TEXT_DECORATION"),
	SLIM_T("TEXT_INDENT"),
	SLIM_T("TEXT_SHADOW"),
	SLIM_T("TEXT_TRANSFORM"),
	SLIM_T("TOP"),
	SLIM_T("UNICODE_BIDI"),
	SLIM_T("VERTICAL_ALIGN"),
	SLIM_T("VISIBILITY"),
	SLIM_T("WHITE_SPACE"),
	SLIM_T("WIDTH"),
	SLIM_T("WORD_SPACING"),
	SLIM_T("X_LINE_COLOR"),
	SLIM_T("X_MARQUEE_INCREMENT"),
	SLIM_T("X_MAX_MARGIN_TOP"),
	SLIM_T("X_MAX_MARGIN_RIGHT"),
	SLIM_T("X_MAX_MARGIN_BOTTOM"),
	SLIM_T("X_MAX_MARGIN_LEFT"),
	SLIM_T("X_MAX_PADDING_TOP"),
	SLIM_T("X_MAX_PADDING_RIGHT"),
	SLIM_T("X_MAX_PADDING_BOTTOM"),
	SLIM_T("X_MAX_PADDING_LEFT"),
	SLIM_T("X_TABLE_RULES"),
	SLIM_T("X_TEXT_STATE"),
	SLIM_T("Z_INDEX"),
	SLIM_T("_WAP_MARQUEE_STYLE"),
	SLIM_T("_WAP_MARQUEE_LOOP"),
	SLIM_T("_WAP_MARQUEE_DIR"),
	SLIM_T("_WAP_MARQUEE_SPEED"),
	SLIM_T("_WAP_ACCESSKEY"),
	SLIM_T("_WAP_INPUT_FORMAT"),
	SLIM_T("_WAP_INPUT_REQUIRED")
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	,SLIM_T("INPUT_FORMAT")
#endif
#ifdef SLIM_CONFIG_CSS_EXTENSION_BROADCAST
	,SLIM_T("USED_KEY_LIST")
	,SLIM_T("RESOLUTION")
	,SLIM_T("RESOLUTION_WIDTH")
	,SLIM_T("RESOLUTION_HEIGHT")
#endif
#ifdef SLIM_CONFIG_CSS_NAV
	,SLIM_T("NAV_UP")
	,SLIM_T("NAV_DOWN")
	,SLIM_T("NAV_LEFT")
	,SLIM_T("NAV_RIGHT")
#endif
};

slim_char *
CSSDict_DebugStyleEnumName(slim_int in_enum)
{
	slim_char *name;

	name = CSSDict_StyleEnumName(in_enum);
	if (slim_strlen(name) > 0)
		return name;
	switch (in_enum) {
	case SLIM_STYLE_ENUM_COLS:
		return SLIM_T("cols");
	case SLIM_STYLE_ENUM_GROUPS:
		return SLIM_T("groups");
	case SLIM_STYLE_ENUM_ROWS:
		return SLIM_T("rows");
	case SLIM_STYLE_ENUM_DOWN:
		return SLIM_T("down");
	case SLIM_STYLE_ENUM_UP:
		return SLIM_T("up");
	case SLIM_STYLE_ENUM_X_LARGER:
		return SLIM_T("x-larger");
	case SLIM_STYLE_ENUM_X_SMALLER:
		return SLIM_T("x-smaller");
	case SLIM_STYLE_ENUM_X_SCROLL:
		return SLIM_T("x-scroll");
	case SLIM_STYLE_ENUM_X_SLIDE:
		return SLIM_T("x-slide");
	case SLIM_STYLE_ENUM_ANON:
		return SLIM_T("ANON");
	case SLIM_STYLE_ENUM_UNDEFINED:
		return SLIM_T("UNDEFINED");
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_T("UNKNOWN");
	}

}

void
TCSSDict_DebugDumpColor(TCSSDict *iself, TStyleTuple_Scalar *in_scalar)
{
	TColor color;

	switch (in_scalar->fFlag & SLIM_STYLE_COLORMASK) {
	case SLIM_STYLE_COLOR_HTML:
		SLIM_CSS_DICT_DP(iself, ("  fColor       = %s", HTMLColorInfo_GetItemName(in_scalar->u.Integer)));
		break;
	case SLIM_STYLE_COLOR_SYSTEM:
		SLIM_CSS_DICT_DP(iself, ("  fColor       = %s", CSSSysColorInfo_GetItemName(in_scalar->u.Integer)));
		break;
	case SLIM_STYLE_COLOR_HEX:
		SLIM_CSS_DICT_DP(iself, ("  fColor       = #%06x", in_scalar->u.Color));
		break;
	case SLIM_STYLE_COLOR_SMALLHEX:
		color = in_scalar->u.Color;
		SLIM_CSS_DICT_DP(iself, ("  fColor       = #%01x%01x%01x", SLIM_COLOR_PEEK_RED(color) / 0x11, SLIM_COLOR_PEEK_GREEN(color) / 0x11, SLIM_COLOR_PEEK_BLUE(color) / 0x11));
		break;
	case SLIM_STYLE_COLOR_RGB:
		color = in_scalar->u.Color;
		SLIM_CSS_DICT_DP(iself, ("  fColor       = rgb(%d,%d,%d)", SLIM_COLOR_PEEK_RED(color), SLIM_COLOR_PEEK_GREEN(color), SLIM_COLOR_PEEK_BLUE(color)));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TCSSDict_DebugDumpScalar(TCSSDict *iself, TStyleTuple_Scalar* in_scalar)
{
	slim_int dec, frac;
	slim_char *s;

	SLIM_ENTER(TCSSDict_DebugDumpScalar);
	SLIM_CSS_DICT_DP(iself, ("  fType        = %s (%d)", cSlim_style_type_name[in_scalar->fType], in_scalar->fType));
	switch (in_scalar->fType) {
	case SLIM_STYLE_TUPLE_INTEGER:
		s = CSSDict_DebugStyleUnitName(in_scalar->fFlag & SLIM_STYLE_UNITMASK);
		SLIM_CSS_DICT_DP(iself, ("  fInteger     = %d %s", in_scalar->u.Integer, s));
		break;
	case SLIM_STYLE_TUPLE_FLOAT:
		s = CSSDict_DebugStyleUnitName(in_scalar->fFlag & SLIM_STYLE_UNITMASK);
		dec = SLIM_DECIMAL_FIXED_POINT_INT(in_scalar->u.Float);
		frac = SLIM_DECIMAL_FIXED_POINT_FRAC(in_scalar->u.Float);
		SLIM_CSS_DICT_DP(iself, ("  fFloat       = %d.%03d %s", dec, frac, s));
		break;
	case SLIM_STYLE_TUPLE_BITFLAG:
		SLIM_CSS_DICT_DP(iself, ("  fBitFlag     = 0x%x", in_scalar->u.BitFlag));
		break;
	case SLIM_STYLE_TUPLE_PIX:
		SLIM_CSS_DICT_DP(iself, ("  fPix         = 0x%x", in_scalar->u.Pix));
		break;
	case SLIM_STYLE_TUPLE_COLOR:
		TCSSDict_DebugDumpColor(iself, in_scalar);
		break;
	}
}

void
TCSSDict_DebugDumpPointer(TCSSDict *iself, TStyleTuple_Pointer* in_pointer)
{
	SLIM_ROM slim_char *s;

	SLIM_ENTER(TCSSDict_DebugDumpPointer);
	SLIM_CSS_DICT_DP(iself, ("  fType        = %s (%d)", cSlim_style_type_name[in_pointer->fType], in_pointer->fType));
	switch (in_pointer->fType) {
	case SLIM_STYLE_TUPLE_STRING:
		if (in_pointer->u.String) {
			s = TString_Locate(in_pointer->u.String);
			SLIM_CSS_DICT_DP(iself, ("  fString     = \"%s\"", s));
			TString_Unlocate(in_pointer->u.String);
		} else {
			SLIM_CSS_DICT_DP(iself, ("  fString     = (slim_nil)"));
		}
		break;
	case SLIM_STYLE_TUPLE_URL:
		if (in_pointer->u.URL) {
			s = TURLString_Locate(in_pointer->u.URL);
			SLIM_CSS_DICT_DP(iself, ("  fURL        = \"%s\"", s));
			TURLString_Unlocate(in_pointer->u.URL);
		} else {
			SLIM_CSS_DICT_DP(iself, ("  fURL        = (slim_nil)"));
		}
		break;
	}
}

void
TCSSDict_DebugDumpScalarPair(TCSSDict *iself, TStyleTuple_ScalarPair* in_pair)
{
	slim_int dec, frac;
	SLIM_ROM slim_char *s;
	
	SLIM_ENTER(TCSSDict_DebugDumpScalarPair);
	SLIM_CSS_DICT_DP(iself, ("  fType        = %s (%d)", cSlim_style_type_name[in_pair->fType], in_pair->fType));
	switch (in_pair->fType) {
	case SLIM_STYLE_TUPLE_SCALARPAIR:
		if (in_pair->fFlagX & SLIM_STYLE_SCALARPAIR_FLOAT) {
			dec = SLIM_DECIMAL_FIXED_POINT_INT(in_pair->fX.uFloat);
			frac = SLIM_DECIMAL_FIXED_POINT_FRAC(in_pair->fX.uFloat);
			s = CSSDict_DebugStyleUnitName(in_pair->fFlagX & SLIM_STYLE_UNITMASK);
			SLIM_CSS_DICT_DP(iself, ("  fX           = %d.%03d %s", dec, frac, s));
		} else {
			s = CSSDict_DebugStyleUnitName(in_pair->fFlagX & SLIM_STYLE_UNITMASK);
			SLIM_CSS_DICT_DP(iself, ("  fX           = %d %s", in_pair->fX.uInteger, s));
		}
		if (in_pair->fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) {
			dec = SLIM_DECIMAL_FIXED_POINT_INT(in_pair->fY.uFloat);
			frac = SLIM_DECIMAL_FIXED_POINT_FRAC(in_pair->fY.uFloat);
			s = CSSDict_DebugStyleUnitName(in_pair->fFlagY & SLIM_STYLE_UNITMASK);
			SLIM_CSS_DICT_DP(iself, ("  fY           = %d.%03d %s", dec, frac, s));
		} else {
			s = CSSDict_DebugStyleUnitName(in_pair->fFlagY & SLIM_STYLE_UNITMASK);
			SLIM_CSS_DICT_DP(iself, ("  fY           = %d %s", in_pair->fY.uInteger, s));
		}
		break;
	}
}

static slim_char *
CSSDict_DebugStyleEdgeName(slim_int in_edge)
{
	switch (in_edge) {
	case SLIM_STYLE_TOP:
		return SLIM_T("TOP");
	case SLIM_STYLE_RIGHT:
		return SLIM_T("RIGHT");
	case SLIM_STYLE_BOTTOM:
		return SLIM_T("BOTTOM");
	case SLIM_STYLE_LEFT:
		return SLIM_T("LEFT");
	}
	return SLIM_T("(unknown)");
}

void
TCSSDict_DebugDumpClipRect(TCSSDict *iself, TStyleTuple_ClipRect* in_rect)
{
	slim_int dec, frac;
	slim_int i;
	slim_char *unit;
	SLIM_ENTER(TCSSDict_DebugDumpClipRect);
	SLIM_CSS_DICT_DP(iself, ("  fType        = %s (%d)", cSlim_style_type_name[in_rect->fType], in_rect->fType));
	for (i = 0; i < SLIM_STYLE_EDGES; i++) {
		slim_char *name = CSSDict_DebugStyleEdgeName(i);
		if (in_rect->fFlags[i] & SLIM_STYLE_CLIPRECT_AUTO) {
			SLIM_CSS_DICT_DP(iself, ("  fValue[%s]   = (auto)", name));
		} else if (in_rect->fFlags[i] & SLIM_STYLE_CLIPRECT_FLOAT) {
			dec = SLIM_DECIMAL_FIXED_POINT_INT(in_rect->fEdges[i].uFloat);
			frac = SLIM_DECIMAL_FIXED_POINT_FRAC(in_rect->fEdges[i].uFloat);
			unit = CSSDict_DebugStyleUnitName(in_rect->fFlags[i] & SLIM_STYLE_UNITMASK);
			SLIM_CSS_DICT_DP(iself, ("  fEdges[%s]   = %d.%03d %s", name, dec, frac, unit));
		} else {
			unit = CSSDict_DebugStyleUnitName(in_rect->fFlags[i] & SLIM_STYLE_UNITMASK);
			SLIM_CSS_DICT_DP(iself, ("  fValue[%s]   = %d %s", name, in_rect->fEdges[i].uInteger, unit));
		}
	}
}

void
TCSSDict_DebugDumpValue(TCSSDict *iself, slim_pix in_value, slim_bool in_disp_chain, slim_bool in_disp_next)
{
	TCSSRuleValue *p;
	
	SLIM_ENTER(TCSSDict_DebugDumpValue);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Rule Value ---- (%x)", in_value));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Rule Value ----"));
	}
	p = TCSSDict_LocateItem(iself, in_value);
	
	if (TCSSRuleValue_GetEnum(p) != SLIM_STYLE_ENUM_ANON) {
		/* enum value */
		TStyleTuple_Scalar *scalar = &p->fTuple.uScalar;
		SLIM_CSS_DICT_DP(iself, ("  fType        = %s (%d)", cSlim_style_type_name[scalar->fType], scalar->fType));
		if (scalar->fEnum < SLIM_STYLE_ENUMS) {
			SLIM_CSS_DICT_DP(iself, ("  fEnum        = %s(%d)", CSSDict_DebugStyleEnumName(scalar->fEnum), scalar->fEnum));
		} else {
			SLIM_CSS_DICT_DP(iself, ("  fEnum        = (%d)", scalar->fEnum));
		}
	} else {
		switch (TCSSRuleValue_GetType(p)) {
		case SLIM_STYLE_TUPLE_INTEGER:
		case SLIM_STYLE_TUPLE_FLOAT:
		case SLIM_STYLE_TUPLE_BITFLAG:
		case SLIM_STYLE_TUPLE_PIX:
		case SLIM_STYLE_TUPLE_COLOR:
			TCSSDict_DebugDumpScalar(iself, &p->fTuple.uScalar);
			break;
		case SLIM_STYLE_TUPLE_STRING:
		case SLIM_STYLE_TUPLE_URL:
			TCSSDict_DebugDumpPointer(iself, &p->fTuple.uPointer);
			break;
		case SLIM_STYLE_TUPLE_SCALARPAIR:
			TCSSDict_DebugDumpScalarPair(iself, &p->fTuple.uScalarPair);
			break;
		case SLIM_STYLE_TUPLE_CLIPRECT:
			TCSSDict_DebugDumpClipRect(iself, &p->fTuple.uClipRect);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}
	TCSSDict_UnlocateItem(iself, in_value);
}

void
TCSSDict_DebugDumpDecl(TCSSDict *iself, slim_pix in_decl, slim_bool in_disp_chain, slim_bool in_disp_next)
{
	TCSSRuleDecl *p;
	
	SLIM_ENTER(TCSSDict_DebugDumpDecl);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Rule Declaration  ---- (%x)", in_decl));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Rule Declaration  ----"));
	}
	p = TCSSDict_LocateItem(iself, in_decl);
	SLIM_CSS_DICT_DP_TOKEN(iself, "  fPropId      =", CSSPropInfo_GetItemName(p->fPropId->fBase.fID), p->fPropId);
	SLIM_CSS_DICT_DP(iself, ("  fSpecificity = %08x", p->fSpecificity));
	SLIM_CSS_DICT_DP(iself, ("  fFlag        = %04x", p->fFlag));
	if (TCSSRuleDecl_IsShorthandDefault(p)) {
		SLIM_CSS_DICT_DP(iself, ("  CSS SHORTHAND DEFAULT VALUE"));
	} else {
		TCSSDict_DebugDumpValue(iself, p->fValue, in_disp_chain, in_disp_next);
	}
	if (in_disp_chain)
		SLIM_CSS_DICT_DP(iself, ("  fNextDecl   = %x", p->fNextDecl));
	if (p->fNextDecl && in_disp_next)
		TCSSDict_DebugDumpDecl(iself, p->fNextDecl, in_disp_chain, in_disp_next);
	TCSSDict_UnlocateItem(iself, in_decl);
}

void
TCSSDict_DebugDumpDeclList(TCSSDict *iself, slim_pix in_decl_list, slim_bool in_disp_chain, slim_bool in_disp_next)
{
	TCSSRuleDeclList *p;
	
	SLIM_ENTER(TCSSDict_DebugDumpDeclList);
	if (in_disp_chain) {
		SLIM_CSS_DICT_DP(iself, ("---- Rule Declaration List ---- (%x)", in_decl_list));
	} else {
		SLIM_CSS_DICT_DP(iself, ("---- Rule Declaration List ----"));
	}
	p = TCSSDict_LocateItem(iself, in_decl_list);
	SLIM_CSS_DICT_DP(iself, ("  fFirstDecl   = %08x", p->fFirstDecl));
	if (p->fFirstDecl)
		TCSSDict_DebugDumpDecl(iself, p->fFirstDecl, in_disp_chain, in_disp_next);
	if (in_disp_chain)
		SLIM_CSS_DICT_DP(iself, ("  fNextDeclList= %x", p->fNextDeclList));
	if (p->fNextDeclList && in_disp_next)
		TCSSDict_DebugDumpDeclList(iself, p->fNextDeclList, in_disp_chain, in_disp_next);
	TCSSDict_UnlocateItem(iself, in_decl_list);
}

TString
TCSSDict_DebugMakeStyleEntryString(TCSSDict *self, TCSSStyleEntry *in_entry, slim_int *out_len)
{
	TCSSRuleValue *value;
	TString result;
	TStringFormatCookie cookie;
	TCSSStyleEntryItem *item;
	slim_int i, len;
	slim_bool quirks_fontsize;
	TStyleTuple *tuple;

	*out_len = 0;
	result = String_NewSS(slim_nil, 0);
	if (result == slim_nil)
		return slim_nil;
	if (in_entry == slim_nil)
		return result;
	TString_ContinueFormat(result, &cookie, 0);

	quirks_fontsize = TCSSParser_HTMLQuirksMode(self->fParser) &&
		!(self->fParser->fClass->fFlag & SLIM_CSS_FLAG_DONOT_ADJUST_FONTSIZE);
	for(i = 0; i < in_entry->fItems; i++) {
		item = &in_entry->fItem[i];
		if (item->fValuePix && item->fPseudo == 0) {
			value = TCSSDict_LockItem(self, item->fValuePix);
			tuple = &value->fTuple;
			if (!TString_FormatSS(result, &cookie, SLIM_T("  "), 2))
				goto error;
			/* tuple name */
			if (!TString_FormatCS(result, &cookie, (slim_char *)TStyleTuple_DebugName(tuple)))
				goto error;
			if (!TString_FormatSS(result, &cookie, SLIM_T(": "), 2))
				goto error;
			/* tuple value */
			if (!CSSDict_AddTupleString(result, &cookie, tuple, quirks_fontsize))
				goto error;
			if (0) {
				if (!TString_FormatSS(result, &cookie, SLIM_T(" !important"), 11))
					goto error;
			}
			if (!TString_FormatSS(result, &cookie, SLIM_T(";\015\012"), 3))
				goto error;
			TCSSDict_UnlockItem(self, item->fValuePix);
		}
	}
	len = TString_EndFormat(result, &cookie);
	*out_len = len;
	return result;

error:
	TCSSDict_UnlockItem(self, item->fValuePix);
	TString_EndFormat(result, &cookie);
	TString_Delete(result);
	return slim_nil;
}
#endif /* SLIM_CONFIG_CSS_DEBUG */
