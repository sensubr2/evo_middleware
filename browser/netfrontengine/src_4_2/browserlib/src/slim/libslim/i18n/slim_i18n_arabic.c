/*
	slim_i18n_arabic.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_ARABIC

/* check character */
slim_int
(slim_i18n_checkch_ar_iso8859_6)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_ar_iso8859_6(in_str, in_len, out_type);
}

slim_int
(slim_i18n_checkch_ar_windows_1256)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_ar_windows_1256(in_str, in_len, out_type);
}


/* get character */
void
(slim_i18n_getch_ar_iso8859_6)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_ar_iso8859_6(in_str,in_len,out_char);
}

void
(slim_i18n_getch_ar_windows_1256)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_ar_windows_1256(in_str,in_len,out_char);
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

void slim_i18n_convch_ar_ucs2_to_iso8859_6(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_6);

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
	else if (ucs2 == 0x060C || ucs2 == 0x061B || ucs2 == 0x061F ||
			 (ucs2 >= 0x061F && ucs2 <= 0x063A) ||
			 (ucs2 >= 0x0640 && ucs2 <= 0x0652))
		out_char->fChar[0] = (slim_char)(ucs2 - 0x0560);
	else{
		if(ucs2 >= 0x0080 && ucs2 <= 0x00FF)
			out_char->fChar[0] = (slim_char)ucs2;
		else
			out_char->fChar[0] = 0x00;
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

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ucs_to_WINDOWS1256_0x0637_0x0652[] = {
	0xD8, 0xD9, 0xDA, 0xDB,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xDC, 0xDD, 0xDE,
	0xDF, 0xE1, 0xE3, 0xE4,
	0xE5, 0xE6, 0xEC, 0xED,
	0xF0, 0xF1, 0xF2, 0xF3,
	0xF5, 0xF6, 0xF8, 0xFA
};

void slim_i18n_convch_ar_ucs2_to_windows1256(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1256);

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
	else if(ucs2 >= 0x0621 && ucs2 <= 0x0636){
		out_char->fChar[0] = (slim_char)(ucs2 - 0x0560);
	}
	else if(ucs2 >= 0x0637 && ucs2 <= 0x0652){
		out_char->fChar[0] = (slim_char)cSlim_ucs_to_WINDOWS1256_0x0637_0x0652[ucs2 - 0x0637];
	}
	else if(ucs2 >= 0x2010 && ucs2 < 0x2040){
		out_char->fChar[0] = (slim_char)cSlim_ucs_to_punct[ucs2 - 0x2010];
	}
	else{
		switch(ucs2){
		case 0x20AC:
			out_char->fChar[0] = 0x80;
			break;
		case 0x067E:
			out_char->fChar[0] = 0x81;
			break;
		case 0x0192:
			out_char->fChar[0] = 0x83;
			break;
		case 0x02C6:
			out_char->fChar[0] = 0x88;
			break;
		case 0x0679:
			out_char->fChar[0] = 0x8A;
			break;
		case 0x0152:
			out_char->fChar[0] = 0x8C;
			break;
		case 0x0686:
			out_char->fChar[0] = 0x8D;
			break;
		case 0x0698:
			out_char->fChar[0] = 0x8E;
			break;
		case 0x0688:
			out_char->fChar[0] = 0x8F;
			break;
		case 0x06AF:
			out_char->fChar[0] = 0x90;
			break;
		case 0x06A9:
			out_char->fChar[0] = 0x98;
			break;
		case 0x2122:
			out_char->fChar[0] = 0x99;
			break;
		case 0x0691:
			out_char->fChar[0] = 0x9A;
			break;
		case 0x0153:
			out_char->fChar[0] = 0x9C;
			break;
		case 0x200C:
			out_char->fChar[0] = 0x9D;
			break;
		case 0x200D:
			out_char->fChar[0] = 0x9E;
			break;
		case 0x06BA:
			out_char->fChar[0] = 0x9F;
			break;
		case 0x060C:
			out_char->fChar[0] = 0xA1;
			break;
		case 0x06BE:
			out_char->fChar[0] = 0xAA;
			break;
		case 0x061B:
			out_char->fChar[0] = 0xBA;
			break;
		case 0x061F:
			out_char->fChar[0] = 0xBF;
			break;
		case 0x06C1:
			out_char->fChar[0] = 0xC0;
			break;
		case 0x200E:
			out_char->fChar[0] = 0xFD;
			break;
		case 0x200F:
			out_char->fChar[0] = 0xFE;
			break;
		case 0x06D2:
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

/* ISO-8859-6 to WINDOWS-1256 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_iso8859_6_WINDOWS1256_0xd7_0xf2[] = {
	0xD8, 0xD9, 0xDA, 0xDB,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xDC, 0xDD, 0xDE,
	0xDF, 0xE1, 0xE3, 0xE4,
	0xE5, 0xE6, 0xEC, 0xED,
	0xF0, 0xF1, 0xF2, 0xF3,
	0xF5, 0xF6, 0xF8, 0xFA
};

static void
slim_i18n_convch_ar_iso8859_6_to_windows1256(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1256);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(in_char->fChar[0] >= 0x80 && in_char->fChar[0] < 0xC1)
			switch(in_char->fChar[0]){
			case 0xA4:
				out_char->fChar[0] = in_char->fChar[0];
				break;
			case 0xAC:
				out_char->fChar[0] = 0xA1;
				break;
			case 0xBB:
				out_char->fChar[0] = 0xBA;
				break;
			case 0xA0:
			case 0xAD:
			case 0xBF:
				*out_char = *in_char;
				break;
			default:
				out_char->fChar[0] = 0x00;
				break;
		}
		else if(in_char->fChar[0] > 0xF2 && in_char->fChar[0] <= 0xFF)
			out_char->fChar[0] = 0x00;
		else if(in_char->fChar[0] > 0xD6 && in_char->fChar[0] < 0xF3)
			out_char->fChar[0] = cSlim_iso8859_6_WINDOWS1256_0xd7_0xf2[in_char->fChar[0] - 0xD7];
		else
			*out_char = *in_char;
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

}

/* WINDOWS-1256 to ISO-8859-6 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_WINDOWS1256_iso8859_6_0xd7_0xff[] = {
	0x00, 0xD7, 0xD8, 0xD9,
	0xDA, 0xE0, 0xE1, 0xE2,
	0xE3, 0x00, 0xE4, 0x00,
	0xE5, 0xE6, 0xE7, 0xE8,
	0x00, 0x00, 0x00, 0x00,
	0x00, 0xE9, 0xEA, 0x00,
	0x00, 0xEB, 0xEC, 0xED,
	0xEE, 0x00, 0xEF, 0xF0,
	0x00, 0xF1, 0x00, 0xF2,
	0x00, 0x00, 0x00, 0x00,
	0x00
};

static void
slim_i18n_convch_ar_windows1256_to_iso8859_6(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_8859_6);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		out_char->fBytes = 1;
		if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0){
			out_char->fChar[0] = 0x00;
		}
		else if(0x9F < in_char->fChar[0] && in_char->fChar[0] < 0xC1)
			switch(in_char->fChar[0]){
			case 0xA1:
				out_char->fChar[0] = 0xAC;
				break;
			case 0xBA:
				out_char->fChar[0] = 0xBB;
				break;
			case 0xA4:
			case 0xBF:
			case 0xA0:
			case 0xAD:
				*out_char = *in_char;
				break;
			default:
				out_char->fChar[0] = 0x00;
				break;
		}
		else if(0xD6 < in_char->fChar[0] && in_char->fChar[0] <= 0xFF)
			out_char->fChar[0] = cSlim_WINDOWS1256_iso8859_6_0xd7_0xff[in_char->fChar[0] - 0xD7];
		else
			*out_char = *in_char;
	}
	else{ /* ASCII */
		*out_char = *in_char;
		out_char->fBytes = 1;
	}
	if(out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

}
static slim_int
TI18NString_Arabic_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	SLIM_ASSERT(in_dest_charset == SLIM_CHARSET_ISO_8859_6 || in_dest_charset == SLIM_CHARSET_WINDOWS_1256);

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
		if(in_dest_charset == SLIM_CHARSET_ISO_8859_6){
			slim_i18n_convch_ar_windows1256_to_iso8859_6(&from_ch, &to_ch);
		}else{
			slim_i18n_convch_ar_iso8859_6_to_windows1256(&from_ch, &to_ch);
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
CharSet_ConvertArabic(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_ISO_8859_6 || in_to_charset == SLIM_CHARSET_WINDOWS_1256);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_ISO_8859_6 || in_from_charset == SLIM_CHARSET_WINDOWS_1256);	
	SLIM_ASSERT(in_from_charset != in_to_charset);
	
	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Arabic_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_ARABIC */
