/*
	slim_i18n_western.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* check character */
#define SLIM_I18N_CHECKCH_en_us_ascii(s,l,ot,ob) (*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot)))

slim_int (slim_i18n_checkch_en_us_ascii)(slim_byte *in_s, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_en_us_ascii(in_s,in_len,out_type);
}

#define slim_i18n_is_iso8859_gr(c) (0xA0 <= (c) && (c) <= 0xFF)
#define slim_i18n_is_iso8859_cr(c) (0x80 <= (c) && (c) <= 0x9F)

#define SLIM_I18N_CHECKCH_la_iso8859_x(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_iso8859_gr((s)[0])){\
		*(ot) = SLIM_I18NCHAR_TYPE_ISO_GR;\
		*(ob) = 1;\
	}else if(slim_i18n_is_iso8859_cr((s)[0])){\
		*(ot) = SLIM_I18NCHAR_TYPE_ISO_CR;\
		*(ob) = 1;\
	}else{\
		*(ob) = -1;\
	}\
}

slim_int slim_i18n_checkch_la_iso8859_x(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_la_iso8859_x(in_str, in_len, out_type, &num);
	return num;
}

slim_int (slim_i18n_checkch_la_iso8859_1)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_iso8859_1(in_str, in_len, out_type);
}

slim_int (slim_i18n_checkch_la_iso8859_15)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_iso8859_15(in_str, in_len, out_type);
}

slim_int (slim_i18n_checkch_la_windows_1252)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_windows_1252(in_str, in_len, out_type);
}

/* get character */
void
slim_i18n_getch_en_us_ascii(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_US_ASCII, SLIM_I18N_CHECKCH_en_us_ascii,num);
}

void
slim_i18n_getch_la_iso8859_X(slim_byte *in_str, slim_int in_len, TI18NChar *out_char, slim_int in_chset)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, in_chset, SLIM_I18N_CHECKCH_la_iso8859_x,num);
}

void
(slim_i18n_getch_la_iso8859_1)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_iso8859_1(in_str,in_len,out_char);
}

void
(slim_i18n_getch_la_iso8859_15)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_iso8859_15(in_str,in_len,out_char);
}

void (slim_i18n_getch_la_windows_1252)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_windows_1252(in_str,in_len,out_char);
}

/* ucs */
void
slim_i18n_convch_en_ucs2_to_us_ascii(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_US_ASCII);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	if(ucs2 > 0x7F)
		return;

	out_char->fChar[0] = (slim_char)ucs2;
	out_char->fBytes = 1;
	if(ucs2 >= 0x20 && ucs2 != 0x7F){
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
		return;
	}
	out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
}

void
slim_i18n_convch_la_ucs2_to_iso8859_1(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_1);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	if(ucs2 > 0xFF)
		return;

	out_char->fChar[0] = (slim_char)ucs2;
	out_char->fBytes = 1;
	if(ucs2 >= 0xA0){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		out_char->fSubType = SLIM_ISO2022_CHSET_ISO_8859_1;
		return;
	}
	if(ucs2 >= 0x80){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
		return;
	}
	if(ucs2 >= 0x20 && ucs2 != 0x7F){
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
		return;
	}
	out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
}

void
slim_i18n_convch_la_ucs2_to_iso8859_15(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_15);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	out_char->fChar[0] = (slim_char)ucs2;
	if (ucs2 > 0xFF) {
		switch(ucs2) {
		case 0x0152:
			out_char->fChar[0] = 0xBC;
			break;
		case 0x0153:
			out_char->fChar[0] = 0xBD;
			break;
		case 0x0160:
			out_char->fChar[0] = 0xA6;
			break;
		case 0x0161:
			out_char->fChar[0] = 0xA8;
			break;
		case 0x0178:
			out_char->fChar[0] = 0xBE;
			break;
		case 0x017D:
			out_char->fChar[0] = 0xB4;
			break;
		case 0x017E:
			out_char->fChar[0] = 0xB8;
			break;
		case 0x20AC:
			out_char->fChar[0] = 0xA4;
			break;
		default:
			out_char->fBytes = -1;		
			break;
		}
		if (out_char->fBytes == 1)
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
	} else if (ucs2 >= 0xA0) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
	} else if (ucs2 >= 0x80) {
		out_char->fBytes = -1;
	} else if (ucs2 >= 0x20 && ucs2 != 0x7F) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
	} else {
		out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
	}
}

void
slim_i18n_convch_la_ucs2_to_windows1252(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1252);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	out_char->fChar[0] = (slim_char)ucs2;
	if (ucs2 > 0xFF) {
		switch(ucs2) {
			/* Windows 1252 0x80-0x9F */
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x201A:
			out_char->fChar[0] = 0x82;
			break;
		case 0x0192:
			out_char->fChar[0] = 0x83;
			break;
		case 0x201E:
			out_char->fChar[0] = 0x84;
			break;
		case 0x2026:
			out_char->fChar[0] = 0x85;
			break;
		case 0x2020:
			out_char->fChar[0] = 0x86;
			break;
		case 0x2021:
			out_char->fChar[0] = 0x87;
			break;
		case 0x02C6:
			out_char->fChar[0] = 0x88;
			break;
		case 0x2030:
			out_char->fChar[0] = 0x89;
			break;
		case 0x0160:
			out_char->fChar[0] = 0x8A;
			break;
		case 0x2039:
			out_char->fChar[0] = 0x8B;
			break;
		case 0x0152:
			out_char->fChar[0] = 0x8C;
			break;
		case 0x017D:
			out_char->fChar[0] = 0x8E;
			break;
		case 0x2018:
			out_char->fChar[0] = 0x91;
			break;
		case 0x2019:
			out_char->fChar[0] = 0x92;
			break;
		case 0x201C:
			out_char->fChar[0] = 0x93;
			break;
		case 0x201D:
			out_char->fChar[0] = 0x94;
			break;
		case 0x2022:
			out_char->fChar[0] = 0x95;
			break;
		case 0x2013:
			out_char->fChar[0] = 0x96;
			break;
		case 0x2014:
			out_char->fChar[0] = 0x97;
			break;
		case 0x02DC:
			out_char->fChar[0] = 0x98;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x0161:
			out_char->fChar[0] = 0x9A;
			break;
		case 0x203A:
			out_char->fChar[0] = 0x9B;
			break;
		case 0x0153:
			out_char->fChar[0] = 0x9C;
			break;
		case 0x017E:
			out_char->fChar[0] = 0x9E;
			break;
		case 0x0178:
			out_char->fChar[0] = 0x9F;
			break;
		default:
			out_char->fBytes = -1;		
			break;
		}
		if (out_char->fBytes == 1)
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
	} else if (ucs2 >= 0xA0) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
	} else if (ucs2 >= 0x80) {
		out_char->fBytes = -1;
	} else if (ucs2 >= 0x20 && ucs2 != 0x7F) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
	} else {
		out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
	}
}

/* API */
slim_int
CharSet_ConvertWestern(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_US_ASCII || in_to_charset == SLIM_CHARSET_ISO_8859_1
				|| in_to_charset == SLIM_CHARSET_ISO_8859_15 || in_to_charset == SLIM_CHARSET_WINDOWS_1252);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_US_ASCII || in_from_charset == SLIM_CHARSET_ISO_8859_1
				|| in_from_charset == SLIM_CHARSET_ISO_8859_15 || in_from_charset == SLIM_CHARSET_WINDOWS_1252);

	return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_to_charset);
}
