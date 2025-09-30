/*
	slim_clib_isctype.c
	Copyright(c) 1996-2002 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */
	
#include <slim/libcore.h>

SLIM_ROM slim_word cSlim_clib_ctype_table[256] = {
	0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 
	0x4, 0x64, 0x424, 0x24, 0x24, 0x424, 0x4, 0x4, 
	0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 
	0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 0x4, 
	0x220, 0x2280100, 0x4000100, 0x1020100, 0x2400100, 0x100, 0x2400100, 0x2200100, 
	0x6200100, 0x6200100, 0x2300100, 0x2408100, 0x6444100, 0x10b01100, 0x14b20100, 0x1400100, 
	0x800098, 0x800098, 0x800098, 0x800098, 0x800098, 0x800098, 0x800098, 0x800098, 
	0x800090, 0x800090, 0xd420100, 0x6480100, 0x4000100, 0x2410100, 0x24000100, 0x1400100, 
	0x5400100, 0x800081, 0x800081, 0x800081, 0x800081, 0x800081, 0x800081, 0x800001, 
	0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 
	0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 0x800001, 
	0x800001, 0x800001, 0x800001, 0x5420100, 0x4000100, 0x5400100, 0x100, 0x8b02100, 
	0x100, 0x800082, 0x800082, 0x800082, 0x800082, 0x800082, 0x800082, 0x800002, 
	0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 
	0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 0x800002, 
	0x800002, 0x800002, 0x800002, 0x40100, 0x100, 0x80100, 0xa00100, 0x4, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
	0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 0x800, 
};

slim_bool
(slim_isctype)(slim_int in_c, slim_int in_type)
{
	SLIM_ENTER(slim_isctype);
	SLIM_ASSERT(0 <= in_c && in_c <= 255);

	return (cSlim_clib_ctype_table[in_c] & in_type) != 0;
}

/* The definitions of 'real' functions (not macros) */

slim_bool
(slim_isupper)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_UPPER);
}

slim_bool
(slim_islower)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_LOWER);
}

slim_bool
(slim_iscntrl_low)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CNTRL_LOW);
}

slim_bool
(slim_isoct)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_OCT);
}

slim_bool
(slim_isdigit)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_DIGIT);
}

slim_bool
(slim_isspace)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_SPACE);
}

slim_bool
(slim_istab)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_TAB);
}

slim_bool
(slim_ishex)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_HEX);
}

slim_bool
(slim_ispunct)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_PUNCT);
}

slim_bool
(slim_isascii_sp)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_ASCII_SP);
}

slim_bool
(slim_iseol)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_EOL);
}

slim_bool
(slim_isnonascii)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_NONASCII);
}

slim_bool
(slim_ishyphen)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_HYPHEN);
}

slim_bool
(slim_isunder_score)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_UNDER_SCORE);
}

slim_bool
(slim_iscomma)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_COMMA);
}

slim_bool
(slim_isplus)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_PLUS);
}

slim_bool
(slim_isequal)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_EQUAL);
}

slim_bool
(slim_iscss_sel_mod)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_SEL_MOD);
}

slim_bool
(slim_iscss_sel_term)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_SEL_TERM);
}

slim_bool
(slim_iscss_propval_delim)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_PROPVAL_DELIM);
}

slim_bool
(slim_isform_no_encode_chars)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_FORM_NO_ENCODE_CHARS);
}

slim_bool
(slim_isrfc2396_mark)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC2396_MARK);
}

slim_bool
(slim_isrfc2396_reserved)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC2396_RESERVED);
}

slim_bool
(slim_isrfc3986_unreserved)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC3986_UNRESERVED);
}

slim_bool
(slim_isrfc3986_gen_delims)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC3986_GEN_DELIMS);
}

slim_bool
(slim_isrfc3986_sub_delims)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC3986_SUB_DELIMS);
}

slim_bool
(slim_isrfc822_specials)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC822_SPECIALS);
}

slim_bool
(slim_isxml_name_1st_ext)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_NAME_1ST_EXT);
}

slim_bool
(slim_isxml_name_ext)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_NAME_EXT);
}

slim_bool
(slim_isxml_close_paren)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_CLOSE_PAREN);
}

slim_bool
(slim_iscntrl)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CNTRL);
}

slim_bool
(slim_isalpha)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_ALPHA);
}

slim_bool
(slim_isalnum)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_ALNUM);
}

slim_bool
(slim_iswhite)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_WHITE);
}

slim_bool
(slim_isxdigit)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XDIGIT);
}

slim_bool
(slim_isgraph)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_GRAPH);
}

slim_bool
(slim_isnongraph)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_NONGRAPH);
}

slim_bool
(slim_isprint)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_PRINT);
}

slim_bool
(slim_iswhite_or_equal)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_WHITE_OR_EQUAL);
}

slim_bool
(slim_iswhite_or_comma)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_WHITE_OR_COMMA);
}

slim_bool
(slim_iscss_nmstart)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_NMSTART);
}

slim_bool
(slim_iscss_nmchar)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_NMCHAR);
}

slim_bool
(slim_iscss_escape)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_ESCAPE);
}

slim_bool
(slim_iscss_sel_delim)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_CSS_SEL_DELIM);
}

slim_bool
(slim_isform_no_encode)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_FORM_NO_ENCODE);
}

slim_bool
(slim_isrfc2396_unreserved)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC2396_UNRESERVED);
}

slim_bool
(slim_isrfc3986_reserved)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC3986_RESERVED);
}

slim_bool
(slim_isrfc822_nonatom)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC822_NONATOM);
}

slim_bool
(slim_isrfc822_wsp)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_RFC822_WSP);
}

slim_bool
(slim_isxml_ver_num)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_VER_NUM);
}

slim_bool
(slim_isxml_encoding_name)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_ENCODING_NAME);
}

slim_bool
(slim_isxml_name_1st)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_NAME_1ST);
}

slim_bool
(slim_isxml_name)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_NAME);
}

slim_bool
(slim_isxml_delim_elem_name)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_DELIM_ELEM_NAME);
}

slim_bool
(slim_isxml_delim_attr_name)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_DELIM_ATTR_NAME);
}

slim_bool
(slim_isxml_delim_attr_value)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_XML_DELIM_ATTR_VALUE);
}

slim_bool
(slim_iswml_var_name_1st)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_WML_VAR_NAME_1ST);
}

slim_bool
(slim_iswml_var_name)(slim_int in_c)
{
	return slim_isctype((in_c), SLIM_CLIB_CTYPE_WML_VAR_NAME);
}

