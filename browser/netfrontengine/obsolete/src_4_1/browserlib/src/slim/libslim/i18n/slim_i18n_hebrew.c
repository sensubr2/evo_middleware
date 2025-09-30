/*
	slim_i18n_hebrew.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_HEBREW

/* check character */
slim_int
(slim_i18n_checkch_he_iso8859_8)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_he_iso8859_8(in_str, in_len, out_type);
}

slim_int
(slim_i18n_checkch_he_windows_1255)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_he_windows_1255(in_str, in_len, out_type);
}

/* get character */
void
(slim_i18n_getch_he_iso8859_8)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_he_iso8859_8(in_str,in_len,out_char);
}

void
(slim_i18n_getch_he_windows_1255)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_he_windows_1255(in_str,in_len,out_char);
}

/* ucs */
/* Unicode to Punctuation table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ucs_to_punct[] = {
	0x00, 0x00, 0x00, 0x96,
	0x97, 0x00, 0x00, 0xDF,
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

void slim_i18n_convch_he_ucs2_to_iso8859_8(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_8);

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
	else if((ucs2 >= 0x05B0 && ucs2 <= 0x05C3) || (ucs2 >= 0x05D0 && ucs2 <= 0x05EA)){
		out_char->fChar[0] = (slim_char)(ucs2 - 0x04F0);
	}
	else if(ucs2 >= 0x05F0 && ucs2 <= 0x05F4){
		out_char->fChar[0] = (slim_char)(ucs2 - 0x051C);
	}
	else if(ucs2 >= 0x2010 && ucs2 < 0x2040){
		out_char->fChar[0] = cSlim_ucs_to_punct[ucs2 - 0x2010];
	}
	else{
		switch(ucs2){
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x0192:
			out_char->fChar[0] = 0x83;
			break;
		case 0x02C6:
			out_char->fChar[0] = 0x88;
			break;
		case 0x02DC:
			out_char->fChar[0] = 0x98;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x20AA:
			out_char->fChar[0] = 0xA4;
			break;
		case 0x00D7:
			out_char->fChar[0] = 0xAA;
			break;
		case 0x00F7:
			out_char->fChar[0] = 0xBA;
			break;
		case 0x200E:
			out_char->fChar[0] = 0xFD;
			break;
		case 0x200F:
			out_char->fChar[0] = 0xFE;
			break;
		default:
			if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
				out_char->fChar[0] = (slim_char)ucs2;
			else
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

void slim_i18n_convch_he_ucs2_to_windows1255(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1255);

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
	else if((ucs2 >= 0x05B0 && ucs2 <= 0x05C3) || (ucs2 >= 0x05D0 && ucs2 <= 0x05EA)){
		out_char->fChar[0] = (slim_char)(ucs2 - 0x04F0);
	}
	else if(ucs2 >= 0x05F0 && ucs2 <= 0x05F4){
		out_char->fChar[0] = (slim_char)(ucs2 - 0x051C);
	}
	else if(ucs2 >= 0x2010 && ucs2 < 0x2040){
		out_char->fChar[0] = (slim_char)cSlim_ucs_to_punct[ucs2 - 0x2010];
	}
	else{
		switch(ucs2){
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x0192:
			out_char->fChar[0] = 0x83;
			break;
		case 0x02C6:
			out_char->fChar[0] = 0x88;
			break;
		case 0x02DC:
			out_char->fChar[0] = 0x98;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x20AA:
			out_char->fChar[0] = 0xA4;
			break;
		case 0x00D7:
			out_char->fChar[0] = 0xAA;
			break;
		case 0x00F7:
			out_char->fChar[0] = 0xBA;
			break;
		case 0x200E:
			out_char->fChar[0] = 0xFD;
			break;
		case 0x200F:
			out_char->fChar[0] = 0xFE;
			break;
		default:
			if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
				out_char->fChar[0] = (slim_char)ucs2;
			else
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

static void
slim_i18n_convch_he_iso8859_8_to_windows1255(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1255);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0){
			out_char->fBytes = -1;
		}
		else if(0xBF < in_char->fChar[0] && in_char->fChar[0] < 0xE0) {
			out_char->fBytes = -1;
		}
		else{
			switch(in_char->fChar[0]){
			case 0xA1:
			case 0xA4:
			case 0xBF:
				/* fall through */
				out_char->fBytes = -1;
			break;
			default:
				*out_char = *in_char;
				out_char->fBytes = 1;
				break;
			}
		}
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
}

static void
slim_i18n_convch_he_windows1255_to_iso8859_8_x(TI18NChar *in_char, TI18NChar *out_char)
{
	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0){
			out_char->fBytes = -1;
		}
		else if(0xBF < in_char->fChar[0] && in_char->fChar[0] < 0xE0) {
			out_char->fBytes = -1;
		}
		else{
			switch(in_char->fChar[0]){
			case 0xA1:
			case 0xA4:
			case 0xBF:
				/* fall through */
				out_char->fBytes = -1;
			break;
			default:
				*out_char = *in_char;
				out_char->fBytes = 1;
				break;
			}
		}
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
}

static void
slim_i18n_convch_he_windows1255_to_iso8859_8(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_8);
	slim_i18n_convch_he_windows1255_to_iso8859_8_x(in_char, out_char);
}

static void
slim_i18n_convch_he_windows1255_to_iso8859_8_i(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_8_I);
	slim_i18n_convch_he_windows1255_to_iso8859_8_x(in_char, out_char);
}

static slim_int
TI18NString_Hebrew_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	SLIM_ASSERT(in_dest_charset == SLIM_CHARSET_ISO_8859_8 || in_dest_charset == SLIM_CHARSET_ISO_8859_8_I || in_dest_charset == SLIM_CHARSET_WINDOWS_1255);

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
		if(in_dest_charset == SLIM_CHARSET_ISO_8859_8){
			slim_i18n_convch_he_windows1255_to_iso8859_8(&from_ch, &to_ch);
		}else if(in_dest_charset == SLIM_CHARSET_ISO_8859_8_I){
			slim_i18n_convch_he_windows1255_to_iso8859_8_i(&from_ch, &to_ch);
		}else{
			slim_i18n_convch_he_iso8859_8_to_windows1255(&from_ch, &to_ch);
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
CharSet_ConvertHebrew(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT((in_from_charset == SLIM_CHARSET_ISO_8859_8 && in_to_charset == SLIM_CHARSET_WINDOWS_1255) ||
				(in_from_charset == SLIM_CHARSET_WINDOWS_1255 && in_to_charset == SLIM_CHARSET_ISO_8859_8) ||
				(in_from_charset == SLIM_CHARSET_WINDOWS_1255 && in_to_charset == SLIM_CHARSET_ISO_8859_8_I));

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	if(in_from_charset != SLIM_CHARSET_WINDOWS_1255 && in_to_charset != SLIM_CHARSET_WINDOWS_1255){	
		slim_memcpy(out_p, inout_ss->s, inout_ss->len);
		return inout_ss->len;
	}	

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Hebrew_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_HEBREW */
