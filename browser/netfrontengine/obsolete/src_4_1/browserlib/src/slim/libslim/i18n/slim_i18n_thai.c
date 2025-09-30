/*
	slim_i18n_thai.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_THAI

/* check character */
slim_int (slim_i18n_checkch_th_windows_874)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_th_windows_874(in_str, in_len, out_type);
}

/* get character */
void (slim_i18n_getch_th_windows_874)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_th_windows_874(in_str,in_len,out_char);
}

void
slim_i18n_convch_th_ucs2_to_windows874(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_874);

	if (in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	if (ucs2 < 0x80 || ucs2 == 0xA0) {
		out_char->fChar[0] = (slim_char)ucs2;
	} else if (ucs2 >= 0x0E01 && ucs2 <= 0x0E5B) {
		switch(ucs2) {
		case 0x0E3B:
		case 0x0E3C:
		case 0x0E3D:
		case 0x0E3E:
			out_char->fBytes = -1;
			break;
		default:
			out_char->fChar[0] = (slim_char)(ucs2 - 0x0D60); 
			break;
		}
	} else {
		switch(ucs2) {
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x2026:
			out_char->fChar[0] = 0x85;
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
		default:
			out_char->fBytes = -1; 
			break;
		}
	}
	if (out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

	if (ucs2 >= 0xA0) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		return;
	}
	if (ucs2 >= 0x80) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
		return;
	}
	if (ucs2 >= 0x20 && ucs2 != 0x7F) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
		return;
	}
	out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
}

/* API */
slim_int
CharSet_ConvertThai(void *out_p, slim_split_ss *inout_ss, slim_int in_charset_out, slim_int in_charset_in)
{
	SLIM_ASSERT(in_charset_out == SLIM_CHARSET_WINDOWS_874);
	SLIM_ASSERT(in_charset_in == SLIM_CHARSET_WINDOWS_874);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	slim_memcpy(out_p, inout_ss->s, inout_ss->len);
	return inout_ss->len;
}

#endif /* SLIM_CONFIG_USE_THAI */
