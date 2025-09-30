/*
	slim_svg_style.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/www/ml/svg/svgdoc.h>
#include <slim/private/www/ml/svg/svgstyle.h>

#ifdef  SLIM_CONFIG_USE_SVG

slim_int
slim_svg_style_attr_to_style_name(slim_int in_tkid)
{
	slim_int name;

	switch (in_tkid) {
	case SLIM_TKID_SVGAT_alignment_baseline:
		name = SLIM_SVG_STYLE_NAME_ALIGNMENT_BASELINE;
		break;
	case SLIM_TKID_SVGAT_audio_level:
		name = SLIM_SVG_STYLE_NAME_AUDIO_LEVEL;
		break;
	case SLIM_TKID_SVGAT_baseline_shift:
		name = SLIM_SVG_STYLE_NAME_BASELINE_SHIFT;
		break;
	case SLIM_TKID_SVGAT_clip:
		name = SLIM_SVG_STYLE_NAME_CLIP;
		break;
	case SLIM_TKID_SVGAT_clip_path:
		name = SLIM_SVG_STYLE_NAME_CLIP_PATH;
		break;
	case SLIM_TKID_SVGAT_clip_rule:
		name = SLIM_SVG_STYLE_NAME_CLIP_RULE;
		break;
	case SLIM_TKID_SVGAT_color:
		name = SLIM_SVG_STYLE_NAME_COLOR;
		break;
	case SLIM_TKID_SVGAT_color_interpolation:
		name = SLIM_SVG_STYLE_NAME_COLOR_INTERPOLATION;
		break;
	case SLIM_TKID_SVGAT_color_interpolation_filters:
		name = SLIM_SVG_STYLE_NAME_COLOR_INTERPOLATION_FILTERS;
		break;
	case SLIM_TKID_SVGAT_color_profile:
		name = SLIM_SVG_STYLE_NAME_COLOR_PROFILE;
		break;
	case SLIM_TKID_SVGAT_color_rendering:
		name = SLIM_SVG_STYLE_NAME_COLOR_RENDERING;
		break;
	case SLIM_TKID_SVGAT_cursor:
		name = SLIM_SVG_STYLE_NAME_CURSOR;
		break;
	case SLIM_TKID_SVGAT_direction:
		name = SLIM_SVG_STYLE_NAME_DIRECTION;
		break;
	case SLIM_TKID_SVGAT_display:
		name = SLIM_SVG_STYLE_NAME_DISPLAY;
		break;
	case SLIM_TKID_SVGAT_display_align:
		name = SLIM_SVG_STYLE_NAME_DISPLAY_ALIGN;
		break;
	case SLIM_TKID_SVGAT_dominant_baseline:
		name = SLIM_SVG_STYLE_NAME_DOMINANT_BASELINE;
		break;
	case SLIM_TKID_SVGAT_enable_background:
		name = SLIM_SVG_STYLE_NAME_ENABLE_BACKGROUND;
		break;
	case SLIM_TKID_SVGAT_fill:
		name = SLIM_SVG_STYLE_NAME_FILL;
		break;
	case SLIM_TKID_SVGAT_fill_opacity:
		name = SLIM_SVG_STYLE_NAME_FILL_OPACITY;
		break;
	case SLIM_TKID_SVGAT_fill_rule:
		name = SLIM_SVG_STYLE_NAME_FILL_RULE;
		break;
	case SLIM_TKID_SVGAT_filter:
		name = SLIM_SVG_STYLE_NAME_FILTER;
		break;
	case SLIM_TKID_SVGAT_flood_color:
		name = SLIM_SVG_STYLE_NAME_FLOOD_COLOR;
		break;
	case SLIM_TKID_SVGAT_flood_opacity:
		name = SLIM_SVG_STYLE_NAME_FLOOD_OPACITY;
		break;
	case SLIM_TKID_SVGAT_font:
		name = SLIM_SVG_STYLE_NAME_FONT;
		break;
	case SLIM_TKID_SVGAT_font_family:
		name = SLIM_SVG_STYLE_NAME_FONT_FAMILY;
		break;
	case SLIM_TKID_SVGAT_font_size:
		name = SLIM_SVG_STYLE_NAME_FONT_SIZE;
		break;
	case SLIM_TKID_SVGAT_font_size_adjust:
		name = SLIM_SVG_STYLE_NAME_FONT_SIZE_ADJUST;
		break;
	case SLIM_TKID_SVGAT_font_stretch:
		name = SLIM_SVG_STYLE_NAME_FONT_STRETCH;
		break;
	case SLIM_TKID_SVGAT_font_style:
		name = SLIM_SVG_STYLE_NAME_FONT_STYLE;
		break;
	case SLIM_TKID_SVGAT_font_variant:
		name = SLIM_SVG_STYLE_NAME_FONT_VARIANT;
		break;
	case SLIM_TKID_SVGAT_font_weight:
		name = SLIM_SVG_STYLE_NAME_FONT_WEIGHT;
		break;
	case SLIM_TKID_SVGAT_glyph_orientation_horizontal:
		name = SLIM_SVG_STYLE_NAME_GLYPH_ORIENTATION_HORIZONTAL;
		break;
	case SLIM_TKID_SVGAT_glyph_orientation_vertical:
		name = SLIM_SVG_STYLE_NAME_GLYPH_ORIENTATION_VERTICAL;
		break;
	case SLIM_TKID_SVGAT_image_rendering:
		name = SLIM_SVG_STYLE_NAME_IMAGE_RENDERING;
		break;
	case SLIM_TKID_SVGAT_kerning:
		name = SLIM_SVG_STYLE_NAME_KERNING;
		break;
	case SLIM_TKID_SVGAT_letter_spacing:
		name = SLIM_SVG_STYLE_NAME_LETTER_SPACING;
		break;
	case SLIM_TKID_SVGAT_lighting_color:
		name = SLIM_SVG_STYLE_NAME_LIGHTING_COLOR;
		break;
	case SLIM_TKID_SVGAT_line_increment:
		name = SLIM_SVG_STYLE_NAME_LINE_INCREMENT;
		break;
	case SLIM_TKID_SVGAT_marker:
		name = SLIM_SVG_STYLE_NAME_MARKER;
		break;
	case SLIM_TKID_SVGAT_marker_end:
		name = SLIM_SVG_STYLE_NAME_MARKER_END;
		break;
	case SLIM_TKID_SVGAT_marker_mid:
		name = SLIM_SVG_STYLE_NAME_MARKER_MID;
		break;
	case SLIM_TKID_SVGAT_marker_start:
		name = SLIM_SVG_STYLE_NAME_MARKER_START;
		break;
	case SLIM_TKID_SVGAT_mask:
		name = SLIM_SVG_STYLE_NAME_MASK;
		break;
	case SLIM_TKID_SVGAT_opacity:
		name = SLIM_SVG_STYLE_NAME_OPACITY;
		break;
	case SLIM_TKID_SVGAT_overflow:
		name = SLIM_SVG_STYLE_NAME_OVERFLOW;
		break;
	case SLIM_TKID_SVGAT_pointer_events:
		name = SLIM_SVG_STYLE_NAME_POINTER_EVENTS;
		break;
	case SLIM_TKID_SVGAT_shape_rendering:
		name = SLIM_SVG_STYLE_NAME_SHAPE_RENDERING;
		break;
	case SLIM_TKID_SVGAT_solid_color:
		name = SLIM_SVG_STYLE_NAME_SOLID_COLOR;
		break;
	case SLIM_TKID_SVGAT_solid_opacity:
		name = SLIM_SVG_STYLE_NAME_SOLID_OPACITY;
		break;
	case SLIM_TKID_SVGAT_stop_color:
		name = SLIM_SVG_STYLE_NAME_STOP_COLOR;
		break;
	case SLIM_TKID_SVGAT_stop_opacity:
		name = SLIM_SVG_STYLE_NAME_STOP_OPACITY;
		break;
	case SLIM_TKID_SVGAT_stroke:
		name = SLIM_SVG_STYLE_NAME_STROKE;
		break;
	case SLIM_TKID_SVGAT_stroke_dasharray:
		name = SLIM_SVG_STYLE_NAME_STROKE_DASHARRAY;
		break;
	case SLIM_TKID_SVGAT_stroke_dashoffset:
		name = SLIM_SVG_STYLE_NAME_STROKE_DASHOFFSET;
		break;
	case SLIM_TKID_SVGAT_stroke_linecap:
		name = SLIM_SVG_STYLE_NAME_STROKE_LINECAP;
		break;
	case SLIM_TKID_SVGAT_stroke_linejoin:
		name = SLIM_SVG_STYLE_NAME_STROKE_LINEJOIN;
		break;
	case SLIM_TKID_SVGAT_stroke_miterlimit:
		name = SLIM_SVG_STYLE_NAME_STROKE_MITERLIMIT;
		break;
	case SLIM_TKID_SVGAT_stroke_opacity:
		name = SLIM_SVG_STYLE_NAME_STROKE_OPACITY;
		break;
	case SLIM_TKID_SVGAT_stroke_width:
		name = SLIM_SVG_STYLE_NAME_STROKE_WIDTH;
		break;
	case SLIM_TKID_SVGAT_text_align:
		name = SLIM_SVG_STYLE_NAME_TEXT_ALIGN;
		break;
	case SLIM_TKID_SVGAT_text_anchor:
		name = SLIM_SVG_STYLE_NAME_TEXT_ANCHOR;
		break;
	case SLIM_TKID_SVGAT_text_decoration:
		name = SLIM_SVG_STYLE_NAME_TEXT_DECORATION;
		break;
	case SLIM_TKID_SVGAT_text_rendering:
		name = SLIM_SVG_STYLE_NAME_TEXT_RENDERING;
		break;
	case SLIM_TKID_SVGAT_unicode_bidi:
		name = SLIM_SVG_STYLE_NAME_UNICODE_BIDI;
		break;
	case SLIM_TKID_SVGAT_vector_effect:
		name = SLIM_SVG_STYLE_NAME_VECTOR_EFFECT;
		break;
	case SLIM_TKID_SVGAT_viewport_fill:
		name = SLIM_SVG_STYLE_NAME_VIEWPORT_FILL;
		break;
	case SLIM_TKID_SVGAT_viewport_fill_opacity:
		name = SLIM_SVG_STYLE_NAME_VIEWPORT_FILL_OPACITY;
		break;
	case SLIM_TKID_SVGAT_visibility:
		name = SLIM_SVG_STYLE_NAME_VISIBILITY;
		break;
	case SLIM_TKID_SVGAT_word_spacing:
		name = SLIM_SVG_STYLE_NAME_WORD_SPACING;
		break;
	case SLIM_TKID_SVGAT_writing_mode:
		name = SLIM_SVG_STYLE_NAME_WRITING_MODE;
		break;
	default:
		SLIM_SVG_TRACE();
		name = SLIM_SVG_STYLE_NAME_UNKNOWN;
		break;
	}
	return name;
}

slim_int
slim_svg_style_style_name_to_attr(slim_int in_tkid)
{
	slim_int attr;

	switch (in_tkid) {
	case SLIM_SVG_STYLE_NAME_ALIGNMENT_BASELINE:
		attr = SLIM_TKID_SVGAT_alignment_baseline;
		break;
	case SLIM_SVG_STYLE_NAME_AUDIO_LEVEL:
		attr = SLIM_TKID_SVGAT_audio_level;
		break;
	case SLIM_SVG_STYLE_NAME_BASELINE_SHIFT:
		attr = SLIM_TKID_SVGAT_baseline_shift;
		break;
	case SLIM_SVG_STYLE_NAME_CLIP:
		attr = SLIM_TKID_SVGAT_clip;
		break;
	case SLIM_SVG_STYLE_NAME_CLIP_PATH:
		attr = SLIM_TKID_SVGAT_clip_path;
		break;
	case SLIM_SVG_STYLE_NAME_CLIP_RULE:
		attr = SLIM_TKID_SVGAT_clip_rule;
		break;
	case SLIM_SVG_STYLE_NAME_COLOR:
		attr = SLIM_TKID_SVGAT_color;
		break;
	case SLIM_SVG_STYLE_NAME_COLOR_INTERPOLATION:
		attr = SLIM_TKID_SVGAT_color_interpolation;
		break;
	case SLIM_SVG_STYLE_NAME_COLOR_INTERPOLATION_FILTERS:
		attr = SLIM_TKID_SVGAT_color_interpolation_filters;
		break;
	case SLIM_SVG_STYLE_NAME_COLOR_PROFILE:
		attr = SLIM_TKID_SVGAT_color_profile;
		break;
	case SLIM_SVG_STYLE_NAME_COLOR_RENDERING:
		attr = SLIM_TKID_SVGAT_color_rendering;
		break;
	case SLIM_SVG_STYLE_NAME_CURSOR:
		attr = SLIM_TKID_SVGAT_cursor;
		break;
	case SLIM_SVG_STYLE_NAME_DIRECTION:
		attr = SLIM_TKID_SVGAT_direction;
		break;
	case SLIM_SVG_STYLE_NAME_DISPLAY:
		attr = SLIM_TKID_SVGAT_display;
		break;
	case SLIM_SVG_STYLE_NAME_DISPLAY_ALIGN:
		attr = SLIM_TKID_SVGAT_display_align;
		break;
	case SLIM_SVG_STYLE_NAME_DOMINANT_BASELINE:
		attr = SLIM_TKID_SVGAT_dominant_baseline;
		break;
	case SLIM_SVG_STYLE_NAME_ENABLE_BACKGROUND:
		attr = SLIM_TKID_SVGAT_enable_background;
		break;
	case SLIM_SVG_STYLE_NAME_FILL:
		attr = SLIM_TKID_SVGAT_fill;
		break;
	case SLIM_SVG_STYLE_NAME_FILL_OPACITY:
		attr = SLIM_TKID_SVGAT_fill_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_FILL_RULE:
		attr = SLIM_TKID_SVGAT_fill_rule;
		break;
	case SLIM_SVG_STYLE_NAME_FILTER:
		attr = SLIM_TKID_SVGAT_filter;
		break;
	case SLIM_SVG_STYLE_NAME_FLOOD_COLOR:
		attr = SLIM_TKID_SVGAT_flood_color;
		break;
	case SLIM_SVG_STYLE_NAME_FLOOD_OPACITY:
		attr = SLIM_TKID_SVGAT_flood_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_FONT:
		attr = SLIM_TKID_SVGAT_font;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_FAMILY:
		attr = SLIM_TKID_SVGAT_font_family;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_SIZE:
		attr = SLIM_TKID_SVGAT_font_size;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_SIZE_ADJUST:
		attr = SLIM_TKID_SVGAT_font_size_adjust;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_STRETCH:
		attr = SLIM_TKID_SVGAT_font_stretch;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_STYLE:
		attr = SLIM_TKID_SVGAT_font_style;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_VARIANT:
		attr = SLIM_TKID_SVGAT_font_variant;
		break;
	case SLIM_SVG_STYLE_NAME_FONT_WEIGHT:
		attr = SLIM_TKID_SVGAT_font_weight;
		break;
	case SLIM_SVG_STYLE_NAME_GLYPH_ORIENTATION_HORIZONTAL:
		attr = SLIM_TKID_SVGAT_glyph_orientation_horizontal;
		break;
	case SLIM_SVG_STYLE_NAME_GLYPH_ORIENTATION_VERTICAL:
		attr = SLIM_TKID_SVGAT_glyph_orientation_vertical;
		break;
	case SLIM_SVG_STYLE_NAME_IMAGE_RENDERING:
		attr = SLIM_TKID_SVGAT_image_rendering;
		break;
	case SLIM_SVG_STYLE_NAME_KERNING:
		attr = SLIM_TKID_SVGAT_kerning;
		break;
	case SLIM_SVG_STYLE_NAME_LETTER_SPACING:
		attr = SLIM_TKID_SVGAT_letter_spacing;
		break;
	case SLIM_SVG_STYLE_NAME_LIGHTING_COLOR:
		attr = SLIM_TKID_SVGAT_lighting_color;
		break;
	case SLIM_SVG_STYLE_NAME_LINE_INCREMENT:
		attr = SLIM_TKID_SVGAT_line_increment;
		break;
	case SLIM_SVG_STYLE_NAME_MARKER:
		attr = SLIM_TKID_SVGAT_marker;
		break;
	case SLIM_SVG_STYLE_NAME_MARKER_END:
		attr = SLIM_TKID_SVGAT_marker_end;
		break;
	case SLIM_SVG_STYLE_NAME_MARKER_MID:
		attr = SLIM_TKID_SVGAT_marker_mid;
		break;
	case SLIM_SVG_STYLE_NAME_MARKER_START:
		attr = SLIM_TKID_SVGAT_marker_start;
		break;
	case SLIM_SVG_STYLE_NAME_MASK:
		attr = SLIM_TKID_SVGAT_mask;
		break;
	case SLIM_SVG_STYLE_NAME_OPACITY:
		attr = SLIM_TKID_SVGAT_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_OVERFLOW:
		attr = SLIM_TKID_SVGAT_overflow;
		break;
	case SLIM_SVG_STYLE_NAME_POINTER_EVENTS:
		attr = SLIM_TKID_SVGAT_pointer_events;
		break;
	case SLIM_SVG_STYLE_NAME_SHAPE_RENDERING:
		attr = SLIM_TKID_SVGAT_shape_rendering;
		break;
	case SLIM_SVG_STYLE_NAME_SOLID_COLOR:
		attr = SLIM_TKID_SVGAT_solid_color;
		break;
	case SLIM_SVG_STYLE_NAME_SOLID_OPACITY:
		attr = SLIM_TKID_SVGAT_solid_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_STOP_COLOR:
		attr = SLIM_TKID_SVGAT_stop_color;
		break;
	case SLIM_SVG_STYLE_NAME_STOP_OPACITY:
		attr = SLIM_TKID_SVGAT_stop_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE:
		attr = SLIM_TKID_SVGAT_stroke;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_DASHARRAY:
		attr = SLIM_TKID_SVGAT_stroke_dasharray;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_DASHOFFSET:
		attr = SLIM_TKID_SVGAT_stroke_dashoffset;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_LINECAP:
		attr = SLIM_TKID_SVGAT_stroke_linecap;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_LINEJOIN:
		attr = SLIM_TKID_SVGAT_stroke_linejoin;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_MITERLIMIT:
		attr = SLIM_TKID_SVGAT_stroke_miterlimit;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_OPACITY:
		attr = SLIM_TKID_SVGAT_stroke_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_STROKE_WIDTH:
		attr = SLIM_TKID_SVGAT_stroke_width;
		break;
	case SLIM_SVG_STYLE_NAME_TEXT_ALIGN:
		attr = SLIM_TKID_SVGAT_text_align;
		break;
	case SLIM_SVG_STYLE_NAME_TEXT_ANCHOR:
		attr = SLIM_TKID_SVGAT_text_anchor;
		break;
	case SLIM_SVG_STYLE_NAME_TEXT_DECORATION:
		attr = SLIM_TKID_SVGAT_text_decoration;
		break;
	case SLIM_SVG_STYLE_NAME_TEXT_RENDERING:
		attr = SLIM_TKID_SVGAT_text_rendering;
		break;
	case SLIM_SVG_STYLE_NAME_UNICODE_BIDI:
		attr = SLIM_TKID_SVGAT_unicode_bidi;
		break;
	case SLIM_SVG_STYLE_NAME_VECTOR_EFFECT:
		attr = SLIM_TKID_SVGAT_vector_effect;
		break;
	case SLIM_SVG_STYLE_NAME_VIEWPORT_FILL:
		attr = SLIM_TKID_SVGAT_viewport_fill;
		break;
	case SLIM_SVG_STYLE_NAME_VIEWPORT_FILL_OPACITY:
		attr = SLIM_TKID_SVGAT_viewport_fill_opacity;
		break;
	case SLIM_SVG_STYLE_NAME_VISIBILITY:
		attr = SLIM_TKID_SVGAT_visibility;
		break;
	case SLIM_SVG_STYLE_NAME_WORD_SPACING:
		attr = SLIM_TKID_SVGAT_word_spacing;
		break;
	case SLIM_SVG_STYLE_NAME_WRITING_MODE:
		attr = SLIM_TKID_SVGAT_writing_mode;
		break;
	default:
		SLIM_ASSERT(slim_false);
		attr = SLIM_TKID_SVGAT_ENUMS; /* for safe */
		break;
	}
	return attr;
}

slim_int
slim_svg_style_keyword_to_style_enum(slim_int in_tkid)
{
	slim_int id;

	switch (in_tkid) {
	case SLIM_TKID_SVGKW_100:
		id = SLIM_SVG_STYLE_ENUM_100;
		break;
	case SLIM_TKID_SVGKW_200:
		id = SLIM_SVG_STYLE_ENUM_200;
		break;
	case SLIM_TKID_SVGKW_300:
		id = SLIM_SVG_STYLE_ENUM_300;
		break;
	case SLIM_TKID_SVGKW_400:
		id = SLIM_SVG_STYLE_ENUM_400;
		break;
	case SLIM_TKID_SVGKW_500:
		id = SLIM_SVG_STYLE_ENUM_500;
		break;
	case SLIM_TKID_SVGKW_600:
		id = SLIM_SVG_STYLE_ENUM_600;
		break;
	case SLIM_TKID_SVGKW_700:
		id = SLIM_SVG_STYLE_ENUM_700;
		break;
	case SLIM_TKID_SVGKW_800:
		id = SLIM_SVG_STYLE_ENUM_800;
		break;
	case SLIM_TKID_SVGKW_900:
		id = SLIM_SVG_STYLE_ENUM_900;
		break;
	case SLIM_TKID_SVGKW_after:
		id = SLIM_SVG_STYLE_ENUM_AFTER;
		break;
	case SLIM_TKID_SVGKW_all:
		id = SLIM_SVG_STYLE_ENUM_ALL;
		break;
	case SLIM_TKID_SVGKW_alphabetic:
		id = SLIM_SVG_STYLE_ENUM_ALPHABETIC;
		break;
	case SLIM_TKID_SVGKW_auto:
		id = SLIM_SVG_STYLE_ENUM_AUTO;
		break;
	case SLIM_TKID_SVGKW_baseline:
		id = SLIM_SVG_STYLE_ENUM_BASELINE;
		break;
	case SLIM_TKID_SVGKW_before:
		id = SLIM_SVG_STYLE_ENUM_BEFORE;
		break;
	case SLIM_TKID_SVGKW_bevel:
		id = SLIM_SVG_STYLE_ENUM_BEVEL;
		break;
	case SLIM_TKID_SVGKW_bidi_override:
		id = SLIM_SVG_STYLE_ENUM_BIDI_OVERRIDE;
		break;
	case SLIM_TKID_SVGKW_block:
		id = SLIM_SVG_STYLE_ENUM_BLOCK;
		break;
	case SLIM_TKID_SVGKW_bold:
		id = SLIM_SVG_STYLE_ENUM_BOLD;
		break;
	case SLIM_TKID_SVGKW_bolder:
		id = SLIM_SVG_STYLE_ENUM_BOLDER;
		break;
	case SLIM_TKID_SVGKW_butt:
		id = SLIM_SVG_STYLE_ENUM_BUTT;
		break;
	case SLIM_TKID_SVGKW_center:
		id = SLIM_SVG_STYLE_ENUM_CENTER;
		break;
	case SLIM_TKID_SVGKW_central:
		id = SLIM_SVG_STYLE_ENUM_CENTRAL;
		break;
	case SLIM_TKID_SVGKW_collapse:
		id = SLIM_SVG_STYLE_ENUM_COLLAPSE;
		break;
	case SLIM_TKID_SVGKW_compact:
		id = SLIM_SVG_STYLE_ENUM_COMPACT;
		break;
	case SLIM_TKID_SVGKW_condensed:
		id = SLIM_SVG_STYLE_ENUM_CONDENSED;
		break;
	case SLIM_TKID_SVGKW_crispEdges:
		id = SLIM_SVG_STYLE_ENUM_CRISPEDGES;
		break;
	case SLIM_TKID_SVGKW_currentColor:
		id = SLIM_SVG_STYLE_ENUM_CURRENTCOLOR;
		break;
	case SLIM_TKID_SVGKW_default:
		id = SLIM_SVG_STYLE_ENUM_DEFAULT;
		break;
	case SLIM_TKID_SVGKW_embed:
		id = SLIM_SVG_STYLE_ENUM_EMBED;
		break;
	case SLIM_TKID_SVGKW_end:
		id = SLIM_SVG_STYLE_ENUM_END;
		break;
	case SLIM_TKID_SVGKW_evenodd:
		id = SLIM_SVG_STYLE_ENUM_EVENODD;
		break;
	case SLIM_TKID_SVGKW_expanded:
		id = SLIM_SVG_STYLE_ENUM_EXPANDED;
		break;
	case SLIM_TKID_SVGKW_extra_condensed:
		id = SLIM_SVG_STYLE_ENUM_EXTRA_CONDENSED;
		break;
	case SLIM_TKID_SVGKW_extra_expanded:
		id = SLIM_SVG_STYLE_ENUM_EXTRA_EXPANDED;
		break;
	case SLIM_TKID_SVGKW_fill:
		id = SLIM_SVG_STYLE_ENUM_FILL;
		break;
	case SLIM_TKID_SVGKW_geometricPrecision:
		id = SLIM_SVG_STYLE_ENUM_GEOMETRICPRECISION;
		break;
	case SLIM_TKID_SVGKW_hanging:
		id = SLIM_SVG_STYLE_ENUM_HANGING;
		break;
	case SLIM_TKID_SVGKW_hidden:
		id = SLIM_SVG_STYLE_ENUM_HIDDEN;
		break;
	case SLIM_TKID_SVGKW_ideographic:
		id = SLIM_SVG_STYLE_ENUM_IDEOGRAPHIC;
		break;
	case SLIM_TKID_SVGKW_inherit:
		id = SLIM_SVG_STYLE_ENUM_INHERIT;
		break;
	case SLIM_TKID_SVGKW_inline_table:
		id = SLIM_SVG_STYLE_ENUM_INLINE_TABLE;
		break;
	case SLIM_TKID_SVGKW_italic:
		id = SLIM_SVG_STYLE_ENUM_ITALIC;
		break;
	case SLIM_TKID_SVGKW_lighter:
		id = SLIM_SVG_STYLE_ENUM_LIGHTER;
		break;
	case SLIM_TKID_SVGKW_linearRGB:
		id = SLIM_SVG_STYLE_ENUM_LINEARRGB;
		break;
	case SLIM_TKID_SVGKW_list_item:
		id = SLIM_SVG_STYLE_ENUM_LIST_ITEM;
		break;
	case SLIM_TKID_SVGKW_lr:
		id = SLIM_SVG_STYLE_ENUM_LR;
		break;
	case SLIM_TKID_SVGKW_lr_tb:
		id = SLIM_SVG_STYLE_ENUM_LR_TB;
		break;
	case SLIM_TKID_SVGKW_ltr:
		id = SLIM_SVG_STYLE_ENUM_LTR;
		break;
	case SLIM_TKID_SVGKW_marker:
		id = SLIM_SVG_STYLE_ENUM_MARKER;
		break;
	case SLIM_TKID_SVGKW_mathematical:
		id = SLIM_SVG_STYLE_ENUM_MATHEMATICAL;
		break;
	case SLIM_TKID_SVGKW_middle:
		id = SLIM_SVG_STYLE_ENUM_MIDDLE;
		break;
	case SLIM_TKID_SVGKW_miter:
		id = SLIM_SVG_STYLE_ENUM_MITER;
		break;
	case SLIM_TKID_SVGKW_narrower:
		id = SLIM_SVG_STYLE_ENUM_NARROWER;
		break;
	case SLIM_TKID_SVGKW_new:
		id = SLIM_SVG_STYLE_ENUM_NEW;
		break;
	case SLIM_TKID_SVGKW_no_change:
		id = SLIM_SVG_STYLE_ENUM_NO_CHANGE;
		break;
	case SLIM_TKID_SVGKW_non_scaling_stroke:
		id = SLIM_SVG_STYLE_ENUM_NON_SCALING_STROKE;
		break;
	case SLIM_TKID_SVGKW_none:
		id = SLIM_SVG_STYLE_ENUM_NONE;
		break;
	case SLIM_TKID_SVGKW_nonzero:
		id = SLIM_SVG_STYLE_ENUM_NONZERO;
		break;
	case SLIM_TKID_SVGKW_normal:
		id = SLIM_SVG_STYLE_ENUM_NORMAL;
		break;
	case SLIM_TKID_SVGKW_oblique:
		id = SLIM_SVG_STYLE_ENUM_OBLIQUE;
		break;
	case SLIM_TKID_SVGKW_optimizeLegibility:
		id = SLIM_SVG_STYLE_ENUM_OPTIMIZELEGIBILITY;
		break;
	case SLIM_TKID_SVGKW_optimizeQuality:
		id = SLIM_SVG_STYLE_ENUM_OPTIMIZEQUALITY;
		break;
	case SLIM_TKID_SVGKW_optimizeSpeed:
		id = SLIM_SVG_STYLE_ENUM_OPTIMIZESPEED;
		break;
	case SLIM_TKID_SVGKW_painted:
		id = SLIM_SVG_STYLE_ENUM_PAINTED;
		break;
	case SLIM_TKID_SVGKW_reset_size:
		id = SLIM_SVG_STYLE_ENUM_RESET_SIZE;
		break;
	case SLIM_TKID_SVGKW_rl:
		id = SLIM_SVG_STYLE_ENUM_RL;
		break;
	case SLIM_TKID_SVGKW_rl_tb:
		id = SLIM_SVG_STYLE_ENUM_RL_TB;
		break;
	case SLIM_TKID_SVGKW_round:
		id = SLIM_SVG_STYLE_ENUM_ROUND;
		break;
	case SLIM_TKID_SVGKW_rtl:
		id = SLIM_SVG_STYLE_ENUM_RTL;
		break;
	case SLIM_TKID_SVGKW_run_in:
		id = SLIM_SVG_STYLE_ENUM_RUN_IN;
		break;
	case SLIM_TKID_SVGKW_sRGB:
		id = SLIM_SVG_STYLE_ENUM_SRGB;
		break;
	case SLIM_TKID_SVGKW_scroll:
		id = SLIM_SVG_STYLE_ENUM_SCROLL;
		break;
	case SLIM_TKID_SVGKW_semi_condensed:
		id = SLIM_SVG_STYLE_ENUM_SEMI_CONDENSED;
		break;
	case SLIM_TKID_SVGKW_semi_expanded:
		id = SLIM_SVG_STYLE_ENUM_SEMI_EXPANDED;
		break;
	case SLIM_TKID_SVGKW_small_caps:
		id = SLIM_SVG_STYLE_ENUM_SMALL_CAPS;
		break;
	case SLIM_TKID_SVGKW_square:
		id = SLIM_SVG_STYLE_ENUM_SQUARE;
		break;
	case SLIM_TKID_SVGKW_start:
		id = SLIM_SVG_STYLE_ENUM_START;
		break;
	case SLIM_TKID_SVGKW_stroke:
		id = SLIM_SVG_STYLE_ENUM_STROKE;
		break;
	case SLIM_TKID_SVGKW_table:
		id = SLIM_SVG_STYLE_ENUM_TABLE;
		break;
	case SLIM_TKID_SVGKW_table_caption:
		id = SLIM_SVG_STYLE_ENUM_TABLE_CAPTION;
		break;
	case SLIM_TKID_SVGKW_table_cell:
		id = SLIM_SVG_STYLE_ENUM_TABLE_CELL;
		break;
	case SLIM_TKID_SVGKW_table_column:
		id = SLIM_SVG_STYLE_ENUM_TABLE_COLUMN;
		break;
	case SLIM_TKID_SVGKW_table_column_group:
		id = SLIM_SVG_STYLE_ENUM_TABLE_COLUMN_GROUP;
		break;
	case SLIM_TKID_SVGKW_table_footer_group:
		id = SLIM_SVG_STYLE_ENUM_TABLE_FOOTER_GROUP;
		break;
	case SLIM_TKID_SVGKW_table_header_group:
		id = SLIM_SVG_STYLE_ENUM_TABLE_HEADER_GROUP;
		break;
	case SLIM_TKID_SVGKW_table_row:
		id = SLIM_SVG_STYLE_ENUM_TABLE_ROW;
		break;
	case SLIM_TKID_SVGKW_table_row_group:
		id = SLIM_SVG_STYLE_ENUM_TABLE_ROW_GROUP;
		break;
	case SLIM_TKID_SVGKW_tb:
		id = SLIM_SVG_STYLE_ENUM_TB;
		break;
	case SLIM_TKID_SVGKW_tb_rl:
		id = SLIM_SVG_STYLE_ENUM_TB_RL;
		break;
	case SLIM_TKID_SVGKW_text_after_edge:
		id = SLIM_SVG_STYLE_ENUM_TEXT_AFTER_EDGE;
		break;
	case SLIM_TKID_SVGKW_text_before_edge:
		id = SLIM_SVG_STYLE_ENUM_TEXT_BEFORE_EDGE;
		break;
	case SLIM_TKID_SVGKW_ultra_condensed:
		id = SLIM_SVG_STYLE_ENUM_ULTRA_CONDENSED;
		break;
	case SLIM_TKID_SVGKW_ultra_expanded:
		id = SLIM_SVG_STYLE_ENUM_ULTRA_EXPANDED;
		break;
	case SLIM_TKID_SVGKW_use_script:
		id = SLIM_SVG_STYLE_ENUM_USE_SCRIPT;
		break;
	case SLIM_TKID_SVGKW_visible:
		id = SLIM_SVG_STYLE_ENUM_VISIBLE;
		break;
	case SLIM_TKID_SVGKW_visibleFill:
		id = SLIM_SVG_STYLE_ENUM_VISIBLEFILL;
		break;
	case SLIM_TKID_SVGKW_visiblePainted:
		id = SLIM_SVG_STYLE_ENUM_VISIBLEPAINTED;
		break;
	case SLIM_TKID_SVGKW_visibleStroke:
		id = SLIM_SVG_STYLE_ENUM_VISIBLESTROKE;
		break;
	case SLIM_TKID_SVGKW_wider:
		id = SLIM_SVG_STYLE_ENUM_WIDER;
		break;
	default:
		id = SLIM_SVG_STYLE_ENUM_UNKNOWN;
		SLIM_SVG_TRACE();
		break;
	}
	return id;
}


/*
 * TSVGStyleTuple
 */
void
TSVGStyleTuple_Tidy(TSVGStyleTuple *self)
{
	slim_memset(self, 0, sizeof(TSVGStyleTuple));
}

slim_int
TSVGStyleTuple_GetHash(TSVGStyleTuple *self)
{
	return slim_ss_hash((slim_char*)self, sizeof(TSVGStyleTuple));
}

slim_bool
TSVGStyleTuple_Equals(TSVGStyleTuple *self, TSVGStyleTuple *in_other)
{
	return (0 == slim_memcmp(self, in_other, sizeof(TSVGStyleTuple)));
}

/*
 * TSVGStyleTupleStore
 */
static slim_opaque
TSVGStyleTupleHash_GetHashKey(void *in_located_item)
{
	TSVGStyleTupleEntry *entry = (TSVGStyleTupleEntry*)in_located_item;
	return (slim_opaque)entry->fTuplePix;
}

static slim_int
TSVGStyleTupleHash_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TVarBag *bag = (TVarBag*)in_key_coll;
	slim_pix tuple_pix;
	TSVGStyleTuple *tuple;
	slim_int hash;

	tuple_pix = (slim_pix)in_item_key;
	tuple = TVarBag_LocateItem(bag, tuple_pix);
	hash = TSVGStyleTuple_GetHash(tuple);
	TVarBag_UnlocateItem(bag, tuple_pix);
	return hash;
}

static slim_int
TSVGStyleTupleHash_ExtHash(slim_opaque in_ext_key)
{
	return TSVGStyleTuple_GetHash((TSVGStyleTuple*)in_ext_key);
}

static slim_bool
TSVGStyleTupleHash_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TVarBag *bag = (TVarBag*)in_key_coll;
	slim_pix tuple_pix;
	TSVGStyleTuple *tuple;
	slim_bool ok;

	tuple_pix = (slim_pix)in_item_key;
	tuple = TVarBag_LocateItem(bag, tuple_pix);
	ok = TSVGStyleTuple_Equals(tuple, (TSVGStyleTuple*)in_ext_key);
	TVarBag_UnlocateItem(bag, tuple_pix);

	return ok;
}

static void *
TSVGStyleTupleHash_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TVarBag_LockItem((TVarBag*)in_item_coll, (slim_pix)in_item);
}

static void
TSVGStyleTupleHash_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TVarBag_UnlockItem((TVarBag*)in_item_coll, (slim_pix)in_item);
}

slim_bool
TSVGStyleTupleStore_Initialize(TSVGStyleTupleStore *self)
{
	slim_bool ok;

	ok = TVarBag_Initialize(&(self->fVarBag));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	THash_Initialize(&(self->fTupleHash), SLIM_CONFIG_SVG_STYLE_HASHSIZE_TUPLE,
					 SLIM_OFFSETOF(TSVGStyleTupleEntry, fHashNext),
					 (slim_opaque)&(self->fVarBag), (slim_opaque)&(self->fVarBag),
					 TSVGStyleTupleHash_GetHashKey, TSVGStyleTupleHash_ItemHash,
					 TSVGStyleTupleHash_ExtHash, TSVGStyleTupleHash_HashEqual,
					 TSVGStyleTupleHash_HashLock, TSVGStyleTupleHash_HashUnlock,
					 &(self->fTupleEntries[0]));

	return slim_true;
}

void
TSVGStyleTupleStore_Finalize(TSVGStyleTupleStore *self)
{
	THash_Finalize(&(self->fTupleHash));
	TVarBag_Finalize(&(self->fVarBag));
}

slim_pix
TSVGStyleTupleStore_RegisterTuple(TSVGStyleTupleStore *self, TSVGStyleTuple *in_tuple)
{
	slim_pix tuple_pix, entry_pix;
	slim_int hash;
	TSVGStyleTupleEntry *entry;
	TSVGStyleTuple *tuple;

	entry_pix = TSVGStyleTupleStore_Find(self, in_tuple, &hash);
	if (!entry_pix) {
		tuple_pix = TSVGStyleTupleStore_NewItem(self, sizeof(TSVGStyleTuple));
		if (!tuple_pix) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}
		entry_pix = TSVGStyleTupleStore_NewItem(self, sizeof(TSVGStyleTupleEntry));
		if (!entry_pix) {
			SLIM_SVG_TRACE();
			TSVGStyleTupleStore_RemoveItem(self, tuple_pix);
			return slim_pix_nil;
		}

		tuple = TSVGStyleTupleStore_LocateItem(self, tuple_pix);
		*tuple = *in_tuple;
		TSVGStyleTupleStore_UnlocateItem(self, tuple_pix);

		entry = TSVGStyleTupleStore_LocateItem(self, entry_pix);
		entry->fTuplePix = tuple_pix;
		TSVGStyleTupleStore_Insert(self, entry_pix, entry, hash);
		TSVGStyleTupleStore_UnlocateItem(self, entry_pix);
	} else {
		entry = TSVGStyleTupleStore_LocateItem(self, entry_pix);
		tuple_pix = entry->fTuplePix;
		TSVGStyleTupleStore_UnlocateItem(self, entry_pix);
	}

	return tuple_pix;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
