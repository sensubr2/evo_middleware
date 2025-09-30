/*
	slim_i18n_south_european.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_SOUTH_EUROPEAN

/* check character */
slim_int
(slim_i18n_checkch_la_iso8859_3)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_iso8859_3(in_str, in_len, out_type);
}

/* get character */
void
(slim_i18n_getch_la_iso8859_3)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_iso8859_3(in_str,in_len,out_char);
}

/* ucs */
/* Unicode to ISO8859-3 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_x011C_x0135[] = {
	0xD8, 0xF8, 0xAB, 0xBB,
	0xD5, 0xF5, 0x00, 0x00,
	0xA6, 0xB6, 0xA1, 0xB1,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0xA9, 0xB9, 0x00, 0x00,
	0xAC, 0xBC
};

void
slim_i18n_convch_la_ucs2_to_iso8859_3(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_3);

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
	else if(0x009F < ucs2 && ucs2 < 0x00FD){
		switch(ucs2){
		case 0xA1:
		case 0xA2:
		case 0xA5:
		case 0xA6:
		case 0xA9:
		case 0xAA:
		case 0xAB:
		case 0xAC:
		case 0xAE:
		case 0xAF:
		case 0xB1:
		case 0xB9:
		case 0xBA:
		case 0xBB:
		case 0xBC:
		case 0xBE:
		case 0xBF:
		case 0xC3:
		case 0xC5:
		case 0xC6:
		case 0xD5:
		case 0xD8:
		case 0xDD:
		case 0xDE:
		case 0xE3:
		case 0xE5:
		case 0xE6:
		case 0xF5:
		case 0xF8:
			/* fall through */
			out_char->fChar[0] = 0x00;
			break;
		default:
			out_char->fChar[0] = (slim_byte)ucs2;
			break;
		}
	}
	else if(0x011B < ucs2 && ucs2 < 0x0136){
		out_char->fChar[0] = cSlim_UCS_x011C_x0135[ucs2 - 0x011C];
	}
	else{
		switch(ucs2){
		case 0x0108:
			out_char->fChar[0] = 0xC6;
			break;
		case 0x0109:
			out_char->fChar[0] = 0xE6;
			break;
		case 0x010A:
			out_char->fChar[0] = 0xC5;
			break;
		case 0x010B:
			out_char->fChar[0] = 0xE5;
			break;
		case 0x015C:
			out_char->fChar[0] = 0xDE;
			break;
		case 0x015D:
			out_char->fChar[0] = 0xFE;
			break;
		case 0x015E:
			out_char->fChar[0] = 0xAA;
			break;
		case 0x015F:
			out_char->fChar[0] = 0xBA;
			break;
		case 0x016C:
			out_char->fChar[0] = 0xDD;
			break;
		case 0x016D:
			out_char->fChar[0] = 0xFD;
			break;
		case 0x017B:
			out_char->fChar[0] = 0xAF;
			break;
		case 0x017C:
			out_char->fChar[0] = 0xBF;
			break;
		case 0x02D8:
			out_char->fChar[0] = 0xA2;
			break;
		case 0x02D9:
			out_char->fChar[0] = 0xFF;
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
CharSet_ConvertSouthEuropean(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_3);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_3);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	slim_memcpy(out_p, inout_ss->s, inout_ss->len);
	return inout_ss->len;
}

#endif /* SLIM_CONFIG_USE_SOUTH_EUROPEAN */
