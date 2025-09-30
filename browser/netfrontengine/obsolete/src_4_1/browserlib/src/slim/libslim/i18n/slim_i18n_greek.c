/*
	slim_i18n_greek.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_GREEK

/* check character */
slim_int
(slim_i18n_checkch_el_iso8859_7)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_el_iso8859_7(in_str, in_len, out_type);
}

slim_int
(slim_i18n_checkch_el_windows_1253)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_el_windows_1253(in_str, in_len, out_type);
}

/* get character */
void
(slim_i18n_getch_el_iso8859_7)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_el_iso8859_7(in_str,in_len,out_char);
}

void
(slim_i18n_getch_el_windows_1253)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_el_windows_1253(in_str,in_len,out_char);
}


/* ucs */
void
slim_i18n_convch_el_ucs2_to_iso8859_7(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_7);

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
	else if (ucs2 >= 0x0388 && ucs2 <= 0x03CE) {
		out_char->fChar[0] = (slim_char)(ucs2 - 0x02D0);
	}
	else{
		switch(ucs2){
		case 0x2018:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x2019:
			out_char->fChar[0] = 0xA2;
			break;
		case 0x20AC:
			out_char->fChar[0] = 0xA4;
			break;
		case 0x20AF:
			out_char->fChar[0] = 0xA5;
			break;
		case 0x037A:
			out_char->fChar[0] = 0xAA;
			break;
		case 0x2015:
			out_char->fChar[0] = 0xAF;
			break;
		case 0x0384:
			out_char->fChar[0] = 0xB4;
			break;
		case 0x0385:
			out_char->fChar[0] = 0xB5;
			break;
		case 0x0386:
			out_char->fChar[0] = 0xB6;
			break;
		default:
			if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
				out_char->fChar[0] = (slim_char)ucs2;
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

/* Unicode to Windows-1253 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ucs_to_windows1253[] = {
	0x00, 0x00, 0x00, 0x96,
	0x97, 0xAF, 0x00, 0x00,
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
slim_i18n_convch_el_ucs2_to_windows1253(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1253);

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
	else if(ucs2 >= 0x2010 && ucs2 < 0x2040){
		out_char->fChar[0] = (slim_char)cSlim_ucs_to_windows1253[ucs2 - 0x2010];
	}
	else if(ucs2 >= 0x0388 && ucs2 <= 0x03CE){
		out_char->fChar[0] = (slim_char)(ucs2 - 0x02D0);
	}
	else{
		switch(ucs2){
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x0192:
			out_char->fChar[0] = 0x83;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x0385:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x0386:
			out_char->fChar[0] = 0xA2;
			break;
		case 0x0384:
			out_char->fChar[0] = 0xB4;
			break;
		default:
			if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
				out_char->fChar[0] = (slim_char)ucs2;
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

/* converter in LangSet */

/* ISO8859-7 to WINDOWS-1253 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ISO8859_7_xA0_xB6[] = {
	0xA0, 0x91, 0x92, 0xA3,
	0x80, 0x00, 0xA6, 0xA7,
	0xA8, 0xA9, 0x00, 0xAB,
	0xAC, 0xAD, 0x00, 0xAF,
	0xB0, 0xB1, 0xB2, 0xB3,
	0xB4, 0xA1, 0xA2
};

void
slim_i18n_convch_el_iso8859_7_to_windows1253(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1253);
	SLIM_ASSERT(in_char->fCharSet == SLIM_CHARSET_ISO_8859_7 && out_char->fCharSet == SLIM_CHARSET_WINDOWS_1253);

	if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xA0){
		out_char->fBytes = -1;
		return;
	}
	else if(in_char->fChar[0] >= 0xA0 && in_char->fChar[0] <= 0xB6){
		out_char->fChar[0] = cSlim_ISO8859_7_xA0_xB6[in_char->fChar[0] - 0xA0];
	}
	else{
		switch(in_char->fChar[0]){
		case 0xD2:
		case 0xFF:
			out_char->fChar[0] = 0x00;
			break;
		default:
			*out_char = *in_char;
			break;
		}
	}
	out_char->fBytes = (out_char->fChar[0] == 0x00) ? -1 : 1;

	return;
}

/* WINDOWS-1253 to ISO8859-7 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_WINDOWS1253_0xA0_0xB6[] = {
	0xA0, 0xB5, 0xB6, 0xA3,
	0x00, 0x00, 0xA6, 0xA7,
	0xA8, 0xA9, 0x00, 0xAB,
	0xAC, 0xAD, 0x00, 0xAF,
	0xB0, 0xB1, 0xB2, 0xB3,
	0xB4, 0x00, 0x00
};

void
slim_i18n_convch_el_windows1253_to_iso8859_7(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_7);
	SLIM_ASSERT(in_char->fCharSet == SLIM_CHARSET_WINDOWS_1253 && out_char->fCharSet == SLIM_CHARSET_ISO_8859_7);

	if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xA0){
		switch(in_char->fChar[0]){
		case 0x80:
			out_char->fChar[0] = 0xA4;
			break;
		case 0x91:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x92:
			out_char->fChar[0] = 0xA2;
			break;
		default:
			out_char->fChar[0] = 0x00;
			break;
		}
	}
	else if (in_char->fChar[0] >= 0xA0 && in_char->fChar[0] <= 0xB6){
		out_char->fChar[0] = cSlim_WINDOWS1253_0xA0_0xB6[in_char->fChar[0] - 0xA0];
	}
	else{
		switch(in_char->fChar[0]){
		case 0xD2:
		case 0xFF:
			out_char->fChar[0] = 0x00;
			break;
		default:
			*out_char = *in_char;
			break;
		}
	}
	out_char->fBytes = (out_char->fChar[0] == 0x00) ? -1 : 1;

	return;
}

static slim_int
TI18NString_Greek_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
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
		if(in_dest_charset == SLIM_CHARSET_ISO_8859_7){
			slim_i18n_convch_el_windows1253_to_iso8859_7(&from_ch, &to_ch);
		}
		else{
			slim_i18n_convch_el_iso8859_7_to_windows1253(&from_ch, &to_ch);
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
CharSet_ConvertGreek(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_7 || in_to_charset == SLIM_CHARSET_WINDOWS_1253);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_7 || in_from_charset == SLIM_CHARSET_WINDOWS_1253);
	SLIM_ASSERT(in_from_charset != in_to_charset);

	if(out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Greek_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_GREEK */
