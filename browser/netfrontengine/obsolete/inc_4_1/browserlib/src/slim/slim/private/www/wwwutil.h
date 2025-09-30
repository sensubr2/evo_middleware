/*
	wwwutil.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WWWUTIL_H_PRIVATE
#define SLIM_WWW_WWWUTIL_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

/*                 */
/* frameset schema */
/*                 */

/*               */
/* frameset info */
/*               */



/* www value */

/* split */
enum {
	SLIM_SPLIT_HTMLATTR_COOKIE = 0,
	SLIM_SPLIT_HTMLATTR_VALUE,
	SLIM_SPLIT_HTMLATTR_NAME,
	SLIM_SPLIT_HTMLATTR_SPLITS
};

enum {
	SLIM_SCRIPT_MIME_NOT_SCRIPT = -2,
	SLIM_SCRIPT_MIME_PARAM_ERROR = -1,
	SLIM_SCRIPT_MIME_STRICT = 0,
	SLIM_SCRIPT_MIME_LOOSE
};

/* API */

#define slim_www_read_html_frameborder(s,len) (slim_www_read_html_yesno01((s),(len)))

#define slim_www_read_align(s,len) slim_www_read_alignX((s),(len),slim_false)
#define slim_www_read_x_align(s,len) slim_www_read_alignX((s),(len),slim_true)
#define slim_www_check_script_mime(s, len) slim_www_parse_script_mime_x((s), (len), slim_true, slim_nil, slim_nil)
#define slim_www_parse_script_mime(s, len, param_s, param_len) slim_www_parse_script_mime_x((s), (len), slim_false, (param_s), (param_len))
#define slim_www_parse_script_header_mime(s, len, param_s, param_len) slim_www_parse_script_mime_x((s), (len), slim_true, (param_s), (param_len))

SLIM_END_C_LINKAGE

#endif
