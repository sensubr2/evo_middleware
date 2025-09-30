/*
	slim_i18n_cyrillic.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_CYRILLIC

/* check character */
slim_int
(slim_i18n_checkch_la_iso8859_5)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_iso8859_5(in_str, in_len, out_type);
}

slim_int
(slim_i18n_checkch_la_windows_1251)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_windows_1251(in_str, in_len, out_type);
}

slim_int (slim_i18n_checkch_ru_koi8r)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_ru_koi8r(in_str, in_len, out_type);
}

/* get character */
void
(slim_i18n_getch_la_iso8859_5)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_iso8859_5(in_str,in_len,out_char);
}

void
(slim_i18n_getch_la_windows_1251)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_windows_1251(in_str,in_len,out_char);
}

void (slim_i18n_getch_ru_koi8r)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_ru_koi8r(in_str,in_len,out_char);
}

/* ucs */
/* Unicode to Punctuation table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ucs_to_punct[] = {
	0x00, 0x00, 0x00, 0x96,
	0x97, 0x00, 0x00, 0x00,
	0x91, 0x92, 0x82, 0x00,
	0x93, 0x94, 0x84, 0x00,
	0x86, 0x87, 0x95, 0x00,
	0x00, 0x00, 0x85, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x89, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x8B, 0x9B, 0x00,
	0x00, 0x00, 0x00, 0x00
};

void
slim_i18n_convch_la_ucs2_to_iso8859_5(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_5);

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
	else if(0x0400 < ucs2 && ucs2 < 0x0460){
		if(ucs2 == 0x040D){
			out_char->fChar[0] = 0x00;
		}
		else{
			out_char->fChar[0] = (slim_byte)(ucs2 - 0x0360);
		}
	}
	else{
		switch(ucs2){
		case 0xA0:
			out_char->fChar[0] = (slim_byte)ucs2;
			break;
		case 0x2116:
			out_char->fChar[0] = 0xF0;
			break;
		case 0xA7:
			out_char->fChar[0] = 0xFD;
			break;
		case 0xAD:
			out_char->fChar[0] = 0xAD;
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

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_to_WINDOWS1251_x0400_x040F[] = {
	0x00, 0xA8, 0x80, 0x81,
	0xAA, 0xBD, 0xB2, 0xAF,
	0xA3, 0x8A, 0x8C, 0x8E,
	0x8D, 0x00, 0xA1, 0x8F
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_to_WINDOWS1251_x0450_x045F[] = {
	0x00, 0xB8, 0x90, 0x83,
	0xBA, 0xBE, 0xB3, 0xBF,
	0xBC, 0x9A, 0x9C, 0x9E,
	0x9D, 0x00, 0xA2, 0x9F
};

void
slim_i18n_convch_la_ucs2_to_windows1251(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1251);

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
	else if(0x03FF < ucs2 && ucs2 < 0x0410){
		out_char->fChar[0] = cSlim_UCS_to_WINDOWS1251_x0400_x040F[ucs2 - 0x0400];
	}
	else if(0x040F < ucs2 && ucs2 < 0x0450){
		out_char->fChar[0] = (slim_byte)(ucs2 - 0x0350);
	}
	else if(0x044F < ucs2 && ucs2 < 0x0460){
		out_char->fChar[0] = cSlim_UCS_to_WINDOWS1251_x0450_x045F[ucs2 - 0x0450];
	}
	else if(0x200F < ucs2 && ucs2 < 0x2040){
		out_char->fChar[0] = cSlim_ucs_to_punct[ucs2 - 0x2010];
	}
	else{
		switch(ucs2){
		case 0x0490:
			out_char->fChar[0] = 0xA5;
			break;
		case 0x0491:
			out_char->fChar[0] = 0xB4;
			break;
		case 0x20AC:
			out_char->fChar[0] = 0x88;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x2116:
			out_char->fChar[0] = 0xB9;
			break;
		case 0xA0:
		case 0xA4:
		case 0xA6:
		case 0xA7:
		case 0xA9:
		case 0xAB:
		case 0xAC:
		case 0xAD:
		case 0xAE:
		case 0xB0:
		case 0xB1:
		case 0xB5:
		case 0xB6:
		case 0xB7:
		case 0xBB:
			/* fall through */
			out_char->fChar[0] = (slim_byte)ucs2;
			break;
		default:
			out_char->fChar[0] = 0x00;
			break;
		}
	}
	if (out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

	if(0x9F < ucs2){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		return;
	}
	if(0x7F < ucs2){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
		return;
	}
	if(0x1F < ucs2 && ucs2 != 0x7F){
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
		return;
	}
	out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
}

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_to_KOI8_R_x0410_x044F[] = {
	0xE1, 0xE2, 0xF7, 0xE7,
	0xE4, 0xE5, 0xF6, 0xFA,
	0xE9, 0xEA, 0xEB, 0xEC,
	0xED, 0xEE, 0xEF, 0xF0,
	0xF2, 0xF3, 0xF4, 0xF5,
	0xE6, 0xE8, 0xE3, 0xFE,
	0xFB, 0xFD, 0xFF, 0xF9,
	0xF8, 0xFC, 0xE0, 0xF1,
	0xC1, 0xC2, 0xD7, 0xC7,
	0xC4, 0xC5, 0xD6, 0xDA,
	0xC9, 0xCA, 0xCB, 0xCC,
	0xCD, 0xCE, 0xCF, 0xD0,
	0xD2, 0xD3, 0xD4, 0xD5,
	0xC6, 0xC8, 0xC3, 0xDE,
	0xDB, 0xDD, 0xDF, 0xD9,
	0xD8, 0xDC, 0xC0, 0xD1
};


void
slim_i18n_convch_ru_ucs2_to_koi8r(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_KOI8_R);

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
	else if(0x7F < ucs2 && ucs2 < 0x0100){
		switch(ucs2){
		case 0x00A0:
			out_char->fChar[0] = 0x9A;
			break;
		case 0x00A9:
			out_char->fChar[0] = 0xBF;
			break;
		case 0x00B0:
			out_char->fChar[0] = 0x9C;
			break;
		case 0x00B2:
			out_char->fChar[0] = 0x9D;
			break;
		case 0x00B7:
			out_char->fChar[0] = 0x9E;
			break;
		case 0x00F7:
			out_char->fChar[0] = 0x9F;
			break;
		default:
			out_char->fChar[0] = 0x00;

		}
	}
	else if(0x0409 < ucs2 && ucs2 < 0x0450){
		out_char->fChar[0] = cSlim_UCS_to_KOI8_R_x0410_x044F[ucs2 - 0x0410];
	}
	else if(0x24FF < ucs2 && ucs2 < 0x253D){
		switch(ucs2){
		case 0x2500:
			out_char->fChar[0] = 0x80;
			break;
		case 0x2502:
			out_char->fChar[0] = 0x81;
			break;
		case 0x250C:
			out_char->fChar[0] = 0x82;
			break;
		case 0x2510:
			out_char->fChar[0] = 0x83;
			break;
		case 0x2514:
			out_char->fChar[0] = 0x84;
			break;
		case 0x2518:
			out_char->fChar[0] = 0x85;
			break;
		case 0x251C:
			out_char->fChar[0] = 0x86;
			break;
		case 0x2524:
			out_char->fChar[0] = 0x87;
			break;
		case 0x252C:
			out_char->fChar[0] = 0x88;
			break;
		case 0x2534:
			out_char->fChar[0] = 0x89;
			break;
		case 0x253C:
			out_char->fChar[0] = 0x8A;
			break;
		default:
			out_char->fChar[0] = 0x00;
		}
	}
	else if(0x254F < ucs2 && ucs2 < 0x256D){
		switch(ucs2){
		case 0x2550:
			out_char->fChar[0] = 0xA0;
			break;
		case 0x2551:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x2552:
			out_char->fChar[0] = 0xA2;
			break;
		default:
			if(0x2553 <= ucs2 && ucs2 <= 0x2561){
				out_char->fChar[0] = (slim_byte)(ucs2 - 0x24AF);
			}else{
				out_char->fChar[0] = (slim_byte)(ucs2 - 0x24AE);
			}
			break;
		}
	}
	else{
		switch(ucs2){
		case 0x0401:
			out_char->fChar[0] = 0xB3;
			break;
		case 0x0451:
			out_char->fChar[0] = 0xA3;
			break;
		case 0x2219:
			out_char->fChar[0] = 0x95;
			break;
		case 0x221A:
			out_char->fChar[0] = 0x96;
			break;
		case 0x2248:
			out_char->fChar[0] = 0x97;
			break;
		case 0x2264:
			out_char->fChar[0] = 0x98;
			break;
		case 0x2265:
			out_char->fChar[0] = 0x99;
			break;
		case 0x2320:
			out_char->fChar[0] = 0x93;
			break;
		case 0x2321:
			out_char->fChar[0] = 0x9B;
			break;
		case 0x2580:
			out_char->fChar[0] = 0x8B;
			break;
		case 0x2584:
			out_char->fChar[0] = 0x8C;
			break;
		case 0x2588:
			out_char->fChar[0] = 0x8D;
			break;
		case 0x258C:
			out_char->fChar[0] = 0x8E;
			break;
		case 0x2590:
			out_char->fChar[0] = 0x8F;
			break;
		case 0x2591:
			out_char->fChar[0] = 0x90;
			break;
		case 0x2592:
			out_char->fChar[0] = 0x91;
			break;
		case 0x2593:
			out_char->fChar[0] = 0x92;
			break;
		case 0x25A0:
			out_char->fChar[0] = 0x94;
			break;
		default:
			out_char->fChar[0] = 0x00;
			break;
		}
	}
	if (out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

	if(0x9F < ucs2){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		return;
	}
	if(0x7F < ucs2){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
		return;
	}
	if(0x1F < ucs2 && ucs2 != 0x7F){
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
		return;
	}
	out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
}

/* ISO-8859-5 to WINDOWS-1251 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_iso8859_5_windows1251_0xA0_0xAF[] = {
	/* 0xA0 - 0xAF */
	0xA0, 0xA8, 0x80, 0x81,
	0xAA, 0xBD, 0xB2, 0xAF,
	0xA3, 0x8A, 0x8C, 0x8E,
	0x8D, 0xAD, 0xA1, 0x8F,
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_iso8859_5_windows1251_0xF0_0xFF[] = {
	/* 0xF0 - 0xFF */
	0xB9, 0xB8, 0x90, 0x83,
	0xBA, 0xBE, 0xB3, 0xBF,
	0xBC, 0x9A, 0x9C, 0x9E,
	0x9D, 0xA7, 0xA2, 0x9F
};

void
slim_i18n_convch_la_iso8859_5_to_windows1251(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1251);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0){
			out_char->fChar[0] = 0x00;
		}
		else if(0x9F < in_char->fChar[0] && in_char->fChar[0] < 0xB0){
			out_char->fChar[0] = cSlim_iso8859_5_windows1251_0xA0_0xAF[in_char->fChar[0] - 0xA0];
		}
		else if(0xEF < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
			out_char->fChar[0] = cSlim_iso8859_5_windows1251_0xF0_0xFF[in_char->fChar[0] - 0xF0];
		}
		else {
			out_char->fChar[0] = (slim_byte)(in_char->fChar[0] + 0x10);
		}
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

}

/* ISO-8859-5 to KOI8-R table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_iso8859_5_koi8_r[] = {
	0xE1, 0xE2, 0xF7, 0xE7,
	0xE4, 0xE5, 0xF6, 0xFA,
	0xE9, 0xEA, 0xEB, 0xEC,
	0xED, 0xEE, 0xEF, 0xF0,
	0xF2, 0xF3, 0xF4, 0xF5,
	0xE6, 0xE8, 0xE3, 0xFE,
	0xFB, 0xFD, 0xFF, 0xF9,
	0xF8, 0xFC, 0xE0, 0xF1,
	0xC1, 0xC2, 0xD7, 0xC7,
	0xC4, 0xC5, 0xD6, 0xDA,
	0xC9, 0xCA, 0xCB, 0xCC,
	0xCD, 0xCE, 0xCF, 0xD0,
	0xD2, 0xD3, 0xD4, 0xD5,
	0xC6, 0xC8, 0xC3, 0xDE,
	0xDB, 0xDD, 0xDF, 0xD9,
	0xD8, 0xDC, 0xC0, 0xD1
};

void
slim_i18n_convch_la_iso8859_5_to_koi8_r(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_KOI8_R);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xB0){
			switch(in_char->fChar[0]){
			case 0xA0:
				out_char->fChar[0] = 0x9A;
				break;
			case 0xA1:
				out_char->fChar[0] = 0xB3;
				break;
			default:
				out_char->fBytes = -1;
				break;
			}
		}
		else if(in_char->fChar[0] >= 0xF0 && in_char->fChar[0] <= 0xFF){
			if(in_char->fChar[0] == 0xF1)
				out_char->fChar[0] = 0xA3;
			else
				out_char->fBytes = -1;
		}
		else
			out_char->fChar[0] = cSlim_iso8859_5_koi8_r[in_char->fChar[0] - 0xB0];
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
}

/*  WINDOWS-1251 to ISO-8859-5 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_windows1251_iso8859_5_0x80_0xBF[] = {
	/* 0x80 - 0x9F */
	0xA2, 0xA3, 0x00, 0xF3,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xA9, 0x00,
	0xAA, 0xAC, 0xAB, 0xAF,
	0xF2, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xF9, 0x00,
	0xFA, 0xFC, 0xFB, 0xFF,
	0xA0, 0xAE, 0xFE, 0xA8,
	0x00, 0x00, 0x00, 0xFD,
	0xA1, 0x00, 0xA4, 0x00,
	0x00, 0xAD, 0x00, 0xA7,
	0x00, 0x00, 0xA6, 0xF6,
	0x00, 0x00, 0x00, 0x00,
	0xF1, 0xF0, 0xF4, 0x00,
	0xF8, 0xA5, 0xF5, 0xF7
};

void
slim_i18n_convch_la_windows1251_to_iso8859_5(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_5);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(0x7F < in_char->fChar[0] && in_char->fChar[0] <= 0xBF) 
			out_char->fChar[0] = cSlim_windows1251_iso8859_5_0x80_0xBF[in_char->fChar[0] - 0x80];
		else if(0xC0 <= in_char->fChar[0] && in_char->fChar[0] <= 0xFF)
			out_char->fChar[0] = (slim_byte)(in_char->fChar[0] - 0x10); 
	}else{
		*out_char = *in_char;
	}

	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;
}

/* WINDOWS-1251 to KOI8-R table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_windows1251_koi8_r[] = {
	0xE1, 0xE2, 0xF7, 0xE7,
	0xE4, 0xE5, 0xF6, 0xFA,
	0xE9, 0xEA, 0xEB, 0xEC,
	0xED, 0xEE, 0xEF, 0xF0,
	0xF2, 0xF3, 0xF4, 0xF5,
	0xE6, 0xE8, 0xE3, 0xFE,
	0xFB, 0xFD, 0xFF, 0xF9,
	0xF8, 0xFC, 0xE0, 0xF1,
	0xC1, 0xC2, 0xD7, 0xC7,
	0xC4, 0xC5, 0xD6, 0xDA,
	0xC9, 0xCA, 0xCB, 0xCC,
	0xCD, 0xCE, 0xCF, 0xD0,
	0xD2, 0xD3, 0xD4, 0xD5,
	0xC6, 0xC8, 0xC3, 0xDE,
	0xDB, 0xDD, 0xDF, 0xD9,
	0xD8, 0xDC, 0xC0, 0xD1
};

void
slim_i18n_convch_la_windows1251_to_koi8_r(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_KOI8_R);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xC0){
			switch(in_char->fChar[0]){
			case 0xA0:
				out_char->fChar[0] = 0x9A;				
				break;
			case 0xA8:
				out_char->fChar[0] = 0xB3;
				break;
			case 0xA9:
				out_char->fChar[0] = 0xBF;
				break;
			case 0xB0:
				out_char->fChar[0] = 0x9C;
				break;
			case 0xB7:
				out_char->fChar[0] = 0x9E;
				break;
			case 0xB8:
				out_char->fChar[0] = 0xA3;
				break;
			default:
				out_char->fChar[0] = 0x00;
				break;
			}
		}
		else
			out_char->fChar[0] = cSlim_windows1251_koi8_r[in_char->fChar[0] - 0xC0];
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;
}

/* KOI8-R to ISO-8859-5 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_koi8_r_iso8859_5[] = {
	0xEE, 0xD0, 0xD1, 0xD2,
	0xD4, 0xD5, 0xE4, 0xD3,
	0xE5, 0xD8, 0xD9, 0xDA,
	0xDB, 0xDC, 0xDD, 0xDE,
	0xDF, 0xEF, 0xE0, 0xE1,
	0xE2, 0xE3, 0xD6, 0xD2,
	0xEC, 0xEB, 0xD7, 0xE8,
	0xED, 0xE9, 0xE7, 0xEA,
	0xCE, 0xB0, 0xB1, 0xC6,
	0xB4, 0xB5, 0xC4, 0xB3,
	0xC5, 0xB8, 0xB9, 0xBA,
	0xBB, 0xBC, 0xBD, 0xBE,
	0xBF, 0xCF, 0xC0, 0xC1,
	0xC2, 0xC3, 0xB6, 0xB2,
	0xCC, 0xCB, 0xB7, 0xC8,
	0xCD, 0xC9, 0xC7, 0xCA
};

void
slim_i18n_convch_ru_koi8_r_to_iso8859_5(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_5);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xC0){
			switch(in_char->fChar[0]){
			case 0xA3:
				out_char->fChar[0] = 0xF1;
				break;
			case 0xB3:
				out_char->fChar[0] = 0xA1;
				break;
			default:
				out_char->fBytes = -1;
				break;
			}
		}
		else
			out_char->fChar[0] = cSlim_koi8_r_iso8859_5[in_char->fChar[0] - 0xC0];
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
}



/* KOI8-R to WINDOWS-1251 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_koi8_r_windows1251[] = {
	0xFE, 0xE0, 0xE1, 0xF6,
	0xE4, 0xE5, 0xF4, 0xE3,
	0xF5, 0xE8, 0xE9, 0xEA,
	0xEB, 0xEC, 0xED, 0xEE,
	0xEF, 0xFF, 0xF0, 0xF1,
	0xF2, 0xF3, 0xE6, 0xE2,
	0xFC, 0xFB, 0xE7, 0xF8,
	0xFD, 0xF9, 0xF7, 0xFA,
	0xDE, 0xC0, 0xC1, 0xD6,
	0xC4, 0xC5, 0xD4, 0xC3,
	0xD5, 0xC8, 0xC9, 0xCA,
	0xCB, 0xCC, 0xCD, 0xCE,
	0xCF, 0xDF, 0xD0, 0xD1,
	0xD2, 0xD3, 0xC6, 0xC2,
	0xDC, 0xDB, 0xC7, 0xD8,
	0xDD, 0xD9, 0xD7, 0xDA
};

void
slim_i18n_convch_ru_koi8_r_to_windows1251(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1251);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xC0){
			switch(in_char->fChar[0]){
			case 0x9A:
				out_char->fChar[0] = 0xA0;
				break;
			case 0x9C:
				out_char->fChar[0] = 0xB0;
				break;
			case 0x9E:
				out_char->fChar[0] = 0xB7;
				break;
			case 0xA3:
				out_char->fChar[0] = 0xB8;
				break;
			case 0xB3:
				out_char->fChar[0] = 0xA8;
				break;
			case 0xBF:
				out_char->fChar[0] = 0xA9;
				break;
			default:
				out_char->fBytes = -1;
				break;
			}
		}
		else
			out_char->fChar[0] = cSlim_koi8_r_windows1251[in_char->fChar[0] - 0xC0];
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
}

static slim_int
TI18NString_Cyrillic_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num, from_charset;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&to_ch, 0, sizeof(to_ch));
#endif

	SLIM_STRUCT_UNINITIALIZE(to_ch);

	ptr = out_buf;
	written_len = 0;
	from_charset = TCharSetInfo_InfoToID(self->fCharSetInfo);

	TI18NString_Head(self, &itr);
	while(!TI18NStringIterator_IsEnd(&itr)){
		from_ch = *TI18NStringIterator_CurChar(&itr);
		read_len = TI18NStringIterator_ReadLen(&itr);
		if(read_len == 0)
			break;
		TI18NStringIterator_Next(&itr);
		
		if(from_ch.fBytes < 0)
			continue;

		switch(from_charset){
		case SLIM_CHARSET_WINDOWS_1251:
			if(in_dest_charset == SLIM_CHARSET_ISO_8859_5){
				slim_i18n_convch_la_windows1251_to_iso8859_5(&from_ch, &to_ch);
			}else if(in_dest_charset == SLIM_CHARSET_KOI8_R){
				slim_i18n_convch_la_windows1251_to_koi8_r(&from_ch, &to_ch);
			}else{
				SLIM_ASSERT(slim_false);
			}
			break;
		case SLIM_CHARSET_ISO_8859_5:
			if(in_dest_charset == SLIM_CHARSET_WINDOWS_1251){
				slim_i18n_convch_la_iso8859_5_to_windows1251(&from_ch, &to_ch);
			}else if(in_dest_charset == SLIM_CHARSET_KOI8_R){
				slim_i18n_convch_la_iso8859_5_to_koi8_r(&from_ch, &to_ch);
			}else{
				SLIM_ASSERT(slim_false);
			}
			break;
		case SLIM_CHARSET_KOI8_R:
			if(in_dest_charset == SLIM_CHARSET_WINDOWS_1251){
				slim_i18n_convch_ru_koi8_r_to_windows1251(&from_ch, &to_ch);
			}else if(in_dest_charset == SLIM_CHARSET_ISO_8859_5){
				slim_i18n_convch_ru_koi8_r_to_iso8859_5(&from_ch, &to_ch);
			}else{
				SLIM_ASSERT(slim_false);
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

		if(to_ch.fBytes < 0)
			continue;

		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &to_ch, num);
		written_len += to_ch.fBytes;
	}

	*out_read_len = TI18NStringIterator_Offset(&itr);
	return written_len;
}

/* API */
slim_int
CharSet_ConvertCyrillic(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_5 || in_to_charset == SLIM_CHARSET_WINDOWS_1251
		|| in_to_charset == SLIM_CHARSET_KOI8_R);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_5 || in_from_charset == SLIM_CHARSET_WINDOWS_1251
		|| in_from_charset == SLIM_CHARSET_KOI8_R);
	SLIM_ASSERT(in_from_charset != in_to_charset);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Cyrillic_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_CYRILLIC */
