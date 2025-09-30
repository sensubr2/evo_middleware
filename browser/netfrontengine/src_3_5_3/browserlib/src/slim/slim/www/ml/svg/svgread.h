/*
	svgread.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_READ_H
#define SLIM_WWW_SVG_READ_H

#include <slim/libcore.h>
#include <slim/www/ml/svg/svgbase.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

slim_int slim_svg_read_color(slim_char* in_s, slim_int in_len, TColor* out_color, slim_int *inout_of);
#define  slim_svg_read_color_cs(s, color, of) slim_svg_read_color_cs((s), slim_strlen(s), (color), (of))
slim_int slim_svg_read_number(slim_char* in_s, slim_int in_len, slim_fxp* out_fxp, slim_int *inout_of);
#define  slim_svg_read_number_cs(s, fxp, inout_of) slim_svg_read_number((s), slim_strlen(s), (fxp), (inout_of))

#endif /*SLIM_CONFIG_USE_SVG*/

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_READ_H*/
