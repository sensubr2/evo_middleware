/*
	slim_i18n_wchar.c
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

slim_int
slim_i18n_readwchar_x(slim_wchar *out_wchar, slim_char *in_s, slim_int in_len, slim_i18n_mbsinfo *in_info)
{
	slim_int len;
	len = slim_i18n_fastcharlen(in_s, in_len, &in_info->charlen_info);
	if(len == 0)
		return 0;
	len = SLIM_ABS(len);
	switch (len) {
	case 1:
		*out_wchar = in_s[0];
		break;
	case 2:
		*out_wchar = (in_s[0] << 8) | in_s[1];
		break;
	default:
		*out_wchar = (in_s[0] << 16) | (in_s[1] << 8) | in_s[2];
		break;
	}
	return len;
}

slim_int
slim_i18n_writewchar_x(slim_wchar in_wc, slim_char *out_s, slim_int in_len)
{
	SLIM_ASSERT(in_wc >= 0x80);
	if (in_wc < 0x100) {
		out_s[0] = (slim_char)in_wc;
		return 1;
	} else if (in_wc < 0x10000) {
		out_s[0] = (slim_char)(in_wc >> 8);
		out_s[1] = (slim_char)in_wc;
		return 2;
	} else {
		out_s[0] = (slim_char)(in_wc >> 16);
		out_s[1] = (slim_char)(in_wc >> 8);
		out_s[2] = (slim_char)in_wc;
		return 3;
	}
}

slim_int
slim_i18n_wchartouchar_x(slim_wchar in_wc, slim_int in_arch_charset)
{
	slim_char buf[SLIM_I18N_MBCHAR_MAXLEN];
	TI18NChar ch;
	slim_int len;
	SLIM_ASSERT(in_wc >= 0x80);
	len = slim_i18n_writewchar_x(in_wc, buf, sizeof buf);
	if (TI18NChar_ReadString(&ch, buf, len, in_arch_charset)) {
		if (TI18NChar_Convert(&ch, SLIM_CHARSET_UCS_2BE)) {
			return (ch.fChar[0] << 8) | ch.fChar[1];
		}
	}
	return -1;
}

slim_wchar
slim_i18n_uchartowchar_x(slim_int in_uc, slim_int in_arch_charset)
{
	TI18NChar ch;
	SLIM_ASSERT(in_uc >= 0x80);
	TI18NChar_Init(&ch, SLIM_CHARSET_UCS_2BE);
	ch.fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	ch.fChar[0] = (slim_char)(in_uc >> 8);
	ch.fChar[1] = (slim_char)in_uc;
	ch.fBytes = 2;
	if (TI18NChar_Convert(&ch, in_arch_charset)) {
		switch (ch.fBytes) {
		case 1:
			return ch.fChar[0];
		case 2:
			return (ch.fChar[0] << 8) | ch.fChar[1];
		default:
			return (ch.fChar[0] << 16) | (ch.fChar[1] << 8) | ch.fChar[2];
		}
	}
	return -1;
}

slim_int
slim_i18n_ucharchangecase_x(slim_int in_uc, slim_bool in_upper)
{
	TI18NChar ch;
	SLIM_ASSERT(in_uc >= 0x80);
	TI18NChar_Init(&ch, SLIM_CHARSET_UCS_2BE);
	ch.fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	ch.fChar[0] = (slim_char)(in_uc >> 8);
	ch.fChar[1] = (slim_char)in_uc;
	ch.fBytes = 2;
	TI18NChar_ToLowerOrUpper(&ch, in_upper);
	return ch.fChar[0] << 8 | ch.fChar[1];
}

slim_wchar
slim_i18n_wcharchangecase_x(slim_wchar in_wc, slim_bool in_upper, slim_int in_arch_charset)
{
	slim_int uc;
	slim_wchar wc;
	SLIM_ASSERT(in_wc >= 0x80);
	uc = slim_i18n_wchartouchar_x(in_wc, in_arch_charset);
	if (uc >= 0x80) {
		uc = slim_i18n_ucharchangecase_x(uc, in_upper);
		if (uc >= 0x80) {
			wc = slim_i18n_uchartowchar_x(uc, in_arch_charset);
			if (wc < 0)
				return in_wc;
			return wc;
		} else {
			return (slim_wchar)uc;
		}
	} else if (uc < 0) {
		return in_wc;
	} else {
		SLIM_ASSERT_MSG(slim_false, "non-ASCII in wchar converted to ASCII in unicode");
		if (in_upper)
			return (slim_wchar)slim_toupper(uc);
		else
			return (slim_wchar)slim_tolower(uc);
	}
}
