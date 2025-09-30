/*
	slim_i18n_central_european.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_CENTRAL_EUROPEAN

/* check character */

slim_int
(slim_i18n_checkch_la_iso8859_2)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_iso8859_2(in_str, in_len, out_type);
}

slim_int
(slim_i18n_checkch_la_windows_1250)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_la_windows_1250(in_str, in_len, out_type);
}

/* get character */

void
(slim_i18n_getch_la_iso8859_2)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_iso8859_2(in_str,in_len,out_char);
}

void
(slim_i18n_getch_la_windows_1250)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_la_windows_1250(in_str,in_len,out_char);
}


/* ucs */
/* Unicode to ISO-8859-2 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_to_ISO8859_2_x0100_x017F[] = {
	0x00, 0x00, 0xC3, 0xE3, 
	0xA1, 0xB1, 0xC6, 0xE6, 
	0x00, 0x00, 0x00, 0x00,
	0xC8, 0xE8, 0xCF, 0xEF,
	0xD0, 0xF0, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0xCA, 0xEA, 0xCC, 0xEC,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xC5, 0xE5, 0x00,
	0x00, 0xA5, 0xB5, 0x00,
	0x00, 0xA3, 0xB3, 0xD1,
	0xF1, 0x00, 0x00, 0xD2,
	0xF2, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0xD5, 0xF5, 0x00, 0x00,
	0xC0, 0xE0, 0x00, 0x00,
	0xD8, 0xF8, 0xA6, 0xB6,
	0x00, 0x00, 0xAA, 0xBA,
	0xA9, 0xB9, 0xDE, 0xFE,
	0xAB, 0xBB, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xD9, 0xF9,
	0xDB, 0xFB, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xAC, 0xBC, 0xAF,
	0xBF, 0xAE, 0xBE, 0x00
};

void
slim_i18n_convch_ucs_ucs2_to_iso8859_2(TI18NChar *in_char, TI18NChar *out_char){

	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_2);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	if(ucs2 < 0x80){
		out_char->fChar[0] = (slim_char)ucs2;
	}
	else if(ucs2 >= 0x0100 && ucs2 <= 0x017F){
		out_char->fChar[0] = cSlim_UCS_to_ISO8859_2_x0100_x017F[ucs2 - 0x0100];
	}
	else{
		switch(ucs2){
		case 0x02C7:
			out_char->fChar[0] = 0xB7;
			break;
		case 0x02D8:
			out_char->fChar[0] = 0xA2;
			break;
		case 0x02D9:
			out_char->fChar[0] = 0xFF;
			break;
		case 0x02DB:
			out_char->fChar[0] = 0xB2;
			break;
		case 0x02DD:
			out_char->fChar[0] = 0xBD;
			break;
		default:
			if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
				out_char->fChar[0] = (slim_byte)ucs2;
			else
				out_char->fChar[0] = 0x00;
			break;
		}
	}
	if(out_char->fChar[0] == 0x00)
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

/* Unicode to WINDOWS-1250 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_UCS_to_WINODWS1250_x0100_x017F[] = {
	0x00, 0x00, 0xC3, 0xE3, 
	0xA5, 0xB9, 0xC6, 0xE6, 
	0x00, 0x00, 0x00, 0x00,
	0xC8, 0xE8, 0xCF, 0xEF,
	0xD0, 0xF0, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0xCA, 0xEA, 0xCC, 0xEC,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xC5, 0xE5, 0x00,
	0x00, 0xBC, 0xBE, 0x00,
	0x00, 0xA3, 0xB3, 0xD1,
	0xF1, 0x00, 0x00, 0xD2,
	0xF2, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0xD5, 0xF5, 0x00, 0x00,
	0xC0, 0xE0, 0x00, 0x00,
	0xD8, 0xF8, 0x8C, 0x9C,
	0x00, 0x00, 0xAA, 0xBA,
	0x8A, 0x9A, 0xDE, 0xFE,
	0x8D, 0x9D, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xD9, 0xF9,
	0xDB, 0xFB, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x8F, 0x9F, 0xAF,
	0xBF, 0x8E, 0x9E, 0x00
};

void
slim_i18n_convch_ucs_ucs2_to_windows1250(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1250);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	if(ucs2 < 0x80){
		out_char->fChar[0] = (slim_char)ucs2;
	}
	else if(ucs2 >= 0x0100 && ucs2 <= 0x017F){
		out_char->fChar[0] = cSlim_UCS_to_WINODWS1250_x0100_x017F[ucs2 - 0x0100];
	}
	else if(ucs2 >= 0x2010 && ucs2 < 0x2040){
		out_char->fChar[0] = cSlim_ucs_to_punct[ucs2 - 0x2010];
	}
	else{
		switch(ucs2){
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x02C7:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x02D8:
			out_char->fChar[0] = 0xA2;
			break;
		case 0x02DB:
			out_char->fChar[0] = 0xB2;
			break;
		case 0x02DD:
			out_char->fChar[0] = 0xBD;
			break;
		case 0x02D9:
			out_char->fChar[0] = 0xFF;
			break;
		default:
			if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
				out_char->fChar[0] = (slim_char)ucs2;
			else
				out_char->fChar[0] = 0x00;
			break;
		}
	}
	if (out_char->fChar[0]==0x00)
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

/* ISO-8859-2 to WINDOWS-1250 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ISO8859_2_WINDOWS1250[] = {
	0xA0, 0xA5, 0xA2, 0xA3,
	0xA4, 0xBC, 0x8C, 0xA7,
	0xA8, 0x8A, 0xAA, 0x8D,
	0x8F, 0xAD, 0x8E, 0xAF,
	0xB0, 0xB9, 0xB2, 0xB3,
	0xB4, 0xBE, 0x9C, 0xA1,
	0xB8, 0x9A, 0xBA, 0x9D,
	0x9F, 0xBD, 0x9E
};

static void
slim_i18n_convch_la_iso8859_2_to_windows1250(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1250);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xA0)
			out_char->fChar[0] = 0x00;
		else if(in_char->fChar[0] >= 0xBF && in_char->fChar[0] <= 0xFF)
			*out_char = *in_char;
		else
			out_char->fChar[0] = cSlim_ISO8859_2_WINDOWS1250[in_char->fChar[0] - 0xA0];
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
	out_char->fBytes = (out_char->fChar[0] == 0x00) ? -1 : 1;
}

/* WINDOWS-1250 to ISO-8859-2 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_WINDOWS1250_ISO8859_2[] = {
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xA9, 0x00,
	0xA6, 0xAB, 0xAE, 0xAC,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xB9, 0x00,
	0xB6, 0xBB, 0xBE, 0xBC,
	0xA0, 0xB7, 0xA2, 0xA3,
	0xA4, 0xA1, 0x00, 0xA7,
	0xA8, 0x00, 0xAA, 0x00,
	0x00, 0xAD, 0x00, 0xAF,
	0xB0, 0x00, 0xB2, 0xB3,
	0xB4, 0x00, 0x00, 0x00,
	0xB8, 0xB1, 0xBA, 0x00,
	0xA5, 0xBD, 0xB5
};

static void
slim_i18n_convch_la_windows1250_to_iso8859_2(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_2);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xBF)
			out_char->fChar[0] = cSlim_WINDOWS1250_ISO8859_2[in_char->fChar[0] - 0x80];
		else
			*out_char = *in_char;
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
	out_char->fBytes = (out_char->fChar[0] == 0x00) ? -1 : 1;
}

static slim_int
TI18NString_CentralEuropean_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	ptr = out_buf;
	written_len = 0;
	TI18NString_Head(self, &itr);
	while(!TI18NStringIterator_IsEnd(&itr)){
		from_ch = *TI18NStringIterator_CurChar(&itr);
		read_len = TI18NStringIterator_ReadLen(&itr);
		if(read_len == 0)
			break;
		TI18NStringIterator_Next(&itr);
		
		if(from_ch.fBytes < 0)
			continue;
		if(in_dest_charset == SLIM_CHARSET_ISO_8859_2){
			slim_i18n_convch_la_windows1250_to_iso8859_2(&from_ch, &to_ch);
		}
		else{
			slim_i18n_convch_la_iso8859_2_to_windows1250(&from_ch, &to_ch);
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
CharSet_ConvertCentralEuropean(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_2 || in_to_charset == SLIM_CHARSET_WINDOWS_1250);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_2 || in_from_charset == SLIM_CHARSET_WINDOWS_1250);
	SLIM_ASSERT(in_from_charset != in_to_charset);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_CentralEuropean_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_CENTRAL_EUROPEAN */
