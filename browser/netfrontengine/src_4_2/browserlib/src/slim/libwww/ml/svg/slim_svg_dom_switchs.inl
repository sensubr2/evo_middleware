/*
	slim_svg_dom_switchs.inl
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/*
 * DO NOT EDIT! This file is generated automatically.
 * see make_dom_switch.rb for more detail.
 */


static slim_bool
SVGBound_IsFloatTrait(slim_int in_elem_id, slim_int in_attr_id)
{
	/* properties */
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_audio_level:
	case SLIM_TKID_SVGAT_fill_opacity:
	case SLIM_TKID_SVGAT_font_size:
	case SLIM_TKID_SVGAT_opacity:
	case SLIM_TKID_SVGAT_solid_opacity:
	case SLIM_TKID_SVGAT_stop_opacity:
	case SLIM_TKID_SVGAT_stroke_dashoffset:
	case SLIM_TKID_SVGAT_stroke_miterlimit:
	case SLIM_TKID_SVGAT_stroke_opacity:
	case SLIM_TKID_SVGAT_stroke_width:
	case SLIM_TKID_SVGAT_viewport_fill_opacity:
		return slim_true;

	/* attributes */
	case SLIM_TKID_SVGAT_cx:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_radialGradient:
		case SLIM_TKID_SVGEL_star:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_cy:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_radialGradient:
		case SLIM_TKID_SVGEL_star:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_ir:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_star:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_height:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_offset:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_stop:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_or:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_star:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_r:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_radialGradient:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_rx:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_rect:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_ry:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_rect:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_snapshotTime:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_width:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_x:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_use:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_text:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_x1:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_linearGradient:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_x2:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_linearGradient:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_y:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_use:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_text:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_y1:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_linearGradient:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_y2:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_linearGradient:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	default:
		SLIM_SVG_TRACE();
		return slim_false;
	}
}


