/*
	slim_svg_dom_attr_switchs.inl
	Copyright(c) 2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/*
 * DO NOT EDIT! This file is generated automatically.
 * see make_dom_switch.rb for more detail.
 */


static slim_bool
SVGBound_IsTrait(slim_int in_elem_id, slim_int in_attr_id)
{
	/* properties */
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_audio_level:
	case SLIM_TKID_SVGAT_color:
	case SLIM_TKID_SVGAT_display:
	case SLIM_TKID_SVGAT_fill:
	case SLIM_TKID_SVGAT_fill_opacity:
	case SLIM_TKID_SVGAT_fill_rule:
	case SLIM_TKID_SVGAT_font_family:
	case SLIM_TKID_SVGAT_font_size:
	case SLIM_TKID_SVGAT_font_style:
	case SLIM_TKID_SVGAT_font_weight:
	case SLIM_TKID_SVGAT_opacity:
	case SLIM_TKID_SVGAT_solid_color:
	case SLIM_TKID_SVGAT_solid_opacity:
	case SLIM_TKID_SVGAT_stop_color:
	case SLIM_TKID_SVGAT_stop_opacity:
	case SLIM_TKID_SVGAT_stroke:
	case SLIM_TKID_SVGAT_stroke_dashoffset:
	case SLIM_TKID_SVGAT_stroke_linecap:
	case SLIM_TKID_SVGAT_stroke_linejoin:
	case SLIM_TKID_SVGAT_stroke_miterlimit:
	case SLIM_TKID_SVGAT_stroke_opacity:
	case SLIM_TKID_SVGAT_stroke_width:
	case SLIM_TKID_SVGAT_text_anchor:
	case SLIM_TKID_SVGAT_vector_effect:
	case SLIM_TKID_SVGAT_viewport_fill:
	case SLIM_TKID_SVGAT_viewport_fill_opacity:
	case SLIM_TKID_SVGAT_visibility:
		return slim_true;

	/* attributes */
	case SLIM_TKID_SVGAT_accumulate:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_additive:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_attributeName:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_set:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_baseProfile:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_begin:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_set:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_calcMode:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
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
	case SLIM_TKID_SVGAT_d:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_glyph:
		case SLIM_TKID_SVGEL_missing_glyph:
		case SLIM_TKID_SVGEL_path:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_dur:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_set:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_editable:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_text:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_focusable:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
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
	case SLIM_TKID_SVGAT_nav_right:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_next:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_up:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_up_right:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_up_left:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_prev:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_down:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_down_right:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_down_left:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_nav_left:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_tspan:
		case SLIM_TKID_SVGEL_use:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_gradientUnits:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_linearGradient:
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
	case SLIM_TKID_SVGAT_href:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_font_face_uri:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_handler:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_mpath:
		case SLIM_TKID_SVGEL_prefetch:
		case SLIM_TKID_SVGEL_script:
		case SLIM_TKID_SVGEL_set:
		case SLIM_TKID_SVGEL_use:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_id:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_defs:
		case SLIM_TKID_SVGEL_desc:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_font:
		case SLIM_TKID_SVGEL_font_face_src:
		case SLIM_TKID_SVGEL_font_face_uri:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_glyph:
		case SLIM_TKID_SVGEL_handler:
		case SLIM_TKID_SVGEL_hkern:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_svg:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_use:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_linearGradient:
		case SLIM_TKID_SVGEL_radialGradient:
		case SLIM_TKID_SVGEL_solidColor:
		case SLIM_TKID_SVGEL_stop:
		case SLIM_TKID_SVGEL_tspan:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_keyPoints:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animateMotion:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_keySplines:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_keyTimes:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_max:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_set:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_min:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_set:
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
	case SLIM_TKID_SVGAT_path:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animateMotion:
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
	case SLIM_TKID_SVGAT_repeatCount:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_set:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_repeatDur:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_set:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_restart:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_set:
		case SLIM_TKID_SVGEL_video:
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
	case SLIM_TKID_SVGAT_target:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_listener:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_transform:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_a:
		case SLIM_TKID_SVGEL_circle:
		case SLIM_TKID_SVGEL_ellipse:
		case SLIM_TKID_SVGEL_foreignObject:
		case SLIM_TKID_SVGEL_g:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_line:
		case SLIM_TKID_SVGEL_path:
		case SLIM_TKID_SVGEL_polygon:
		case SLIM_TKID_SVGEL_polyline:
		case SLIM_TKID_SVGEL_rect:
		case SLIM_TKID_SVGEL_switch:
		case SLIM_TKID_SVGEL_text:
		case SLIM_TKID_SVGEL_use:
		case SLIM_TKID_SVGEL_video:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_type:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_audio:
		case SLIM_TKID_SVGEL_handler:
		case SLIM_TKID_SVGEL_image:
		case SLIM_TKID_SVGEL_script:
		case SLIM_TKID_SVGEL_video:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_values:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_animate:
		case SLIM_TKID_SVGEL_animateColor:
		case SLIM_TKID_SVGEL_animateMotion:
		case SLIM_TKID_SVGEL_animateTransform:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_version:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
			return slim_true;
		default:
			SLIM_SVG_TRACE();
			return slim_false;
		}
	case SLIM_TKID_SVGAT_viewBox:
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
	case SLIM_TKID_SVGAT_zoomAndPan:
		switch (in_elem_id) {
		case SLIM_TKID_SVGEL_svg:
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


