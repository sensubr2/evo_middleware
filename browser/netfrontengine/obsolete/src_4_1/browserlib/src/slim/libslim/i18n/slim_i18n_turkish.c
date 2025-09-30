/*
	slim_i18n_turkish.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_TURKISH

/* check character */
slim_int (slim_i18n_checkch_tr_iso8859_9)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_tr_iso8859_9(in_str, in_len, out_type);
}

slim_int (slim_i18n_checkch_tr_windows_1254)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_tr_windows_1254(in_str, in_len, out_type);
}

/* get character */
void
(slim_i18n_getch_tr_iso8859_9)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_tr_iso8859_9(in_str,in_len,out_char);
}

void
(slim_i18n_getch_tr_windows_1254)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_tr_windows_1254(in_str,in_len,out_char);
}

/* ucs */
void
slim_i18n_convch_tr_ucs2_to_iso8859_9(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_9);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fChar[0] = (slim_char)ucs2;
	out_char->fBytes = 1;
	if(ucs2 >= 0xA0){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		/* 6 expect characters */
		switch(ucs2){
		case 0x011E:
			out_char->fChar[0] = 0xD0;
			break;
		case 0x0130:
			out_char->fChar[0] = 0xDD;
			break;
		case 0x015E:
			out_char->fChar[0] = 0xDE;
			break;
		case 0x011F:
			out_char->fChar[0] = 0xF0;
			break;
		case 0x0131:
			out_char->fChar[0] = 0xFD;
			break;
		case 0x015F:
			out_char->fChar[0] = 0xFE;
			break;
		default:
			if(ucs2 > 0xFF) {
				out_char->fChar[0] = 0x00;
				out_char->fBytes = -1;
			}
		}		
		return;
	}
	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;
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

/* Unicode to WINDOWS-1254 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_WINDOWS1254_x2013_x203A[] = {
	0x96, 0x97, 0x00, 0x00,
	0x00, 0x91, 0x92, 0x82,
	0x00, 0x93, 0x94, 0x84,
	0x00, 0x86, 0x87, 0x95,
	0x00, 0x00, 0x00, 0x85,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x89, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x8B, 0x9B
};

void
slim_i18n_convch_tr_ucs2_to_windows1254(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1254);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fChar[0] = (slim_char)ucs2;
	out_char->fBytes = 1;
	if(ucs2 >= 0xA0){
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		if(ucs2 >= 0x2013 && ucs2 <= 0x203A){
			out_char->fChar[0] = cSlim_WINDOWS1254_x2013_x203A[ucs2 - 0x2013];	
		}else {
			/*  16 special characters */
			switch(ucs2){
			case 0x011E:
				out_char->fChar[0] = 0xD0;
				break;
			case 0x0130:
				out_char->fChar[0] = 0xDD;
				break;
			case 0x015E:
				out_char->fChar[0] = 0xDE;
				break;
			case 0x011F:
				out_char->fChar[0] = 0xF0;
				break;
			case 0x0131:
				out_char->fChar[0] = 0xFD;
				break;
			case 0x015F:
				out_char->fChar[0] = 0xFE;
				break;
			case 0x0152:
				out_char->fChar[0] = 0x8C;
				break;
			case 0x0153:
				out_char->fChar[0] = 0x9C;
				break;
			case 0x0160:
				out_char->fChar[0] = 0x8A;
				break;
			case 0x0161:
				out_char->fChar[0] = 0x9A;
				break;
			case 0x0178:
				out_char->fChar[0] = 0x9F;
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
			case 0x20AC:
				out_char->fChar[0] = 0x80;
				break;
			default:
				if(ucs2 > 0xFF) {
					out_char->fChar[0] = 0x00;
					out_char->fBytes = -1;
				}
				break;
			}
			return;
		}
	}
	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;
	if(ucs2 >= 0x80) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ISO_CR;
	}else if(ucs2 >= 0x20 && ucs2 < 0x7F) {
		out_char->fType = SLIM_I18NCHAR_TYPE_ASCII;
	}else{
		out_char->fType = SLIM_I18NCHAR_TYPE_CTRL;
	}
}

/* converters between charsets */
static void
slim_i18n_convch_tr_windows_1254_to_iso_8859_9(TI18NChar *in_from_char, TI18NChar *out_to_char)
{
	TI18NChar_Init(out_to_char, SLIM_CHARSET_ISO_8859_9);

	if(in_from_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_to_char->fBytes = 1;
		if(in_from_char->fChar[0] >=0x80 && in_from_char->fChar[0] < 0xA0)
			out_to_char->fBytes = -1;
		else
			*out_to_char = *in_from_char;
	}
	else{ /* ASCII */
		*out_to_char = *in_from_char;
		out_to_char->fBytes = 1;
	}

	return;
}

static void
slim_i18n_convch_tr_iso_8859_9_to_windows_1254(TI18NChar *in_from_char, TI18NChar *out_to_char)
{
	TI18NChar_Init(out_to_char, SLIM_CHARSET_WINDOWS_1254);

	if(in_from_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_to_char->fBytes = 1;
		if(in_from_char->fChar[0] >=0x80 && in_from_char->fChar[0] < 0xA0)
			out_to_char->fBytes = -1;
		else
			*out_to_char = *in_from_char;
	}
	else{ /* ASCII */
		*out_to_char = *in_from_char;
		out_to_char->fBytes = 1;
	}

	return;
}

static slim_int
TI18NString_Turkish_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	SLIM_ASSERT(in_dest_charset == SLIM_CHARSET_ISO_8859_9 || in_dest_charset == SLIM_CHARSET_WINDOWS_1254);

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
		if(in_dest_charset == SLIM_CHARSET_ISO_8859_9){
			slim_i18n_convch_tr_windows_1254_to_iso_8859_9(&from_ch, &to_ch);
		}else{
			slim_i18n_convch_tr_iso_8859_9_to_windows_1254(&from_ch, &to_ch);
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
CharSet_ConvertTurkish(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_9 || in_to_charset == SLIM_CHARSET_WINDOWS_1254);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_9 || in_from_charset == SLIM_CHARSET_WINDOWS_1254);
	SLIM_ASSERT(in_from_charset != in_to_charset);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Turkish_Convert(&str, &inout_ss->len, out_p, in_to_charset);	

}

#endif /* SLIM_CONFIG_USE_TURKISH */
