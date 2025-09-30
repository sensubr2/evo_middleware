/*
	slim_i18n_nordic.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_NORDIC

/* check character */
slim_int
(slim_i18n_checkch_la_iso8859_10)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_iso8859_10(in_str, in_len, out_type);
}

/* get character */
void
(slim_i18n_getch_la_iso8859_10)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_iso8859_10(in_str,in_len,out_char);
}

/* ucs */
/* Unicode to ISO8859-3 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_x0110_x014D[] = {
	0xA9, 0xB9, 0xA2, 0xB2,
	0x00, 0x00, 0xCC, 0xEC,
	0xCA, 0xEA, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xA3, 0xB3,
	0x00, 0x00, 0x00, 0x00,
	0xA5, 0xB5, 0xA4, 0xB4,
	0x00, 0x00, 0xC7, 0xE7,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xA6, 0xB6,
	0xFF, 0x00, 0x00, 0xA8,
	0xB8, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xD1, 0xF1, 0x00,
	0x00, 0x00, 0xAF, 0xBF,
	0xD2, 0xF2
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_x0160_x017E[] = {
	0xAA, 0xBA, 0x00, 0x00,
	0x00, 0x00, 0xAB, 0xBB,
	0xD7, 0xF7, 0xAE, 0xBE,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xD9, 0xF9,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xAC, 0xBC, 0x00,
};

void
slim_i18n_convch_la_ucs2_to_iso8859_10(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_10);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	if(ucs2 < 0x80){
		out_char->fChar[0] = (slim_byte)ucs2;
	}
	else if(0x009F < ucs2 && ucs2 < 0x00C1){
		switch(ucs2){
		case 0x00A0:
		case 0x00A7:
		case 0x00AD:
		case 0x00B0:
		case 0x00B7:
			out_char->fChar[0] = (slim_byte)ucs2;
			break;
		default:
			out_char->fChar[0] = 0x00;
			break;
		}
	}
	else if(0x00C0 < ucs2 && ucs2 < 0x0100){
		switch(ucs2){
		case 0x00C7:
		case 0x00C8:
		case 0x00CA:
		case 0x00CC:
		case 0x00D1:
		case 0x00D2:
		case 0x00D7:
		case 0x00D9:
		case 0x00E7:
		case 0x00E8:
		case 0x00EA:
		case 0x00EC:
		case 0x00F1:
		case 0x00F2:
		case 0x00F7:
		case 0x00F9:
		case 0x00FF:
			/* fall through */
			out_char->fChar[0] = 0x00;
			break;
		default:
			out_char->fChar[0] = (slim_byte)ucs2;
			break;
		}
	}
	else if(0x010F < ucs2 && ucs2 < 0x014E){
		out_char->fChar[0] = cSlim_UCS_x0110_x014D[ucs2 - 0x0110];
	}
	else if(0x015F < ucs2 && ucs2 < 0x017F){
		out_char->fChar[0] = cSlim_UCS_x0160_x017E[ucs2 - 0x0160];
	}
	else{
		switch(ucs2){
		case 0x0100:
			out_char->fChar[0] = 0xC0;
			break;
		case 0x0101:
			out_char->fChar[0] = 0xE0;
			break;
		case 0x0104:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x0105:
			out_char->fChar[0] = 0xB1;
			break;
		case 0x010C:
			out_char->fChar[0] = 0xC8;
			break;
		case 0x010D:
			out_char->fChar[0] = 0xE8;
			break;
		case 0x2015:
			out_char->fChar[0] = 0xBD;
			break;
		default:
			out_char->fChar[0] = 0x00;
			break;
		}
	}

	if (out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

	if(ucs2 >= 0xA0){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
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

/* API */
slim_int
CharSet_ConvertNordic(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_10);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_10);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	slim_memcpy(out_p, inout_ss->s, inout_ss->len);
	return inout_ss->len;
}

#endif /* SLIM_CONFIG_USE_NORDIC */
