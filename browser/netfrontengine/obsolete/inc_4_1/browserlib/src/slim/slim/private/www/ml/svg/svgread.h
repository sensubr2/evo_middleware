/*
	svgread.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_READ_H_PRIVATE
#define SLIM_WWW_SVG_READ_H_PRIVATE


#include <slim/libcore.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgtypes.h>
#include <slim/www/ml/svg/svgread.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 *  data-type readers. 
 *  - assume that surrounding whitespaces are previously removed.
 *  - accepst s, len, out parameter
 *  - return:
 *    - SLIM_E_OK       : success to read
 *    - SLIM_E_NOTFOUND : no value is given, but legal (i.e. inherit.)
 *    - SLIM_E_INVAL    : illegal syntax
 *    - other negative value (SLIM_E_*) on failure
 */
slim_int slim_svg_read_number_h(slim_char* in_s, slim_int in_len, slim_fxp_h* out_fxp_h, slim_int *inout_of);
slim_int slim_svg_read_number_list(slim_char* in_s, slim_int in_len, TLinearArray* out_list, slim_int *inout_of);
#define  slim_svg_read_number_list_cs(s,list, inout_of) slim_svg_read_number_list(s, slim_strlen(s), list, inout_of) /* for tests */

slim_int slim_svg_read_quantity(slim_char* in_s, slim_int in_len, TFXPQuantity* out_q, slim_int *inout_of);
#define  slim_svg_read_quantity_cs(s, q, inout_of) slim_svg_read_quantity(s, slim_strlen(s), q, inout_of) /* for tests */
slim_int slim_svg_read_path(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *inout_of);
#define  slim_svg_read_path_cs(s, builder, inout_of) slim_svg_read_path(s, slim_strlen(s), builder, inout_of) /* for tests */
slim_int slim_svg_read_path_param(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *inout_of); /* implementation */

slim_int slim_svg_read_transform(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *inout_of);
slim_int slim_svg_read_transform_tm(slim_char* in_s, slim_int in_len, TFXPTransform* out_tm, slim_int *out_of);
#define  slim_svg_read_transform_cs(s, b, inout_of) slim_svg_read_transform(s, slim_strlen(s), b, inout_of) /* for tests */
slim_int slim_svg_read_transform_code(slim_char* in_s, slim_int in_len, slim_half in_command, TFXPCodeBuilder* inout_builder, slim_int *inout_of);

slim_int slim_svg_read_points(slim_char* in_s, slim_int in_len, TFXPCodeBuilder* inout_builder, slim_int *inout_of);
#define  slim_svg_read_points_cs(s, b, inout_of) slim_svg_read_transform(s, slim_strlen(s), b, inout_of) /* for tests */
slim_int slim_svg_read_point(slim_char* in_s, slim_int in_len, slim_fxp* out_x, slim_fxp* out_y, slim_int *inout_of);

slim_int slim_svg_read_fxprect(slim_char* in_s, slim_int in_len, TFXPRect* out_rect, slim_int *inout_of);

slim_int slim_svg_read_view_box(slim_char* in_s, slim_int in_len, TFXPRect *out_viewbox, slim_int *inout_of);
slim_int slim_svg_read_preserve_aspect_ratio(slim_char *in_s, slim_int in_len, TPreserveAspectRatio *out_par);
slim_int slim_svg_read_paint(slim_char *in_s, slim_int in_len, slim_bool* out_current_color, slim_bool* out_inherit, slim_bool* out_color, slim_bool* out_url, slim_char** out_url_s, slim_int* out_url_len, TColor* out_val);
#define  slim_svg_read_paint_cs(in_s, out_current_color, out_inherit, out_color, out_url, out_url_s, out_url_len, out_val) slim_svg_read_paint(in_s, slim_strlen(in_s), out_current_color, out_inherit, out_color, out_url, out_url_s, out_url_len, out_val) 
slim_int slim_svg_code_command_type(slim_int in_id, slim_short* out_type);

slim_int slim_svg_read_time(slim_char* in_s, slim_int in_len, slim_int *out_sstime);
#define  slim_svg_read_time_cs(s, q) slim_svg_read_time(s, slim_strlen(s), q) /* for tests */

typedef  slim_int (*slim_svg_handle_style_proc)(slim_char* in_n, slim_int in_nlen, slim_char* in_v, slim_int in_vlen, void* in_arg);
slim_int slim_svg_read_inline_style(slim_char* in_s, slim_int in_len, slim_svg_handle_style_proc in_proc, void* in_arg);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE
#endif/*SLIM_WWW_SVG_READ_H_PRIVATE*/

