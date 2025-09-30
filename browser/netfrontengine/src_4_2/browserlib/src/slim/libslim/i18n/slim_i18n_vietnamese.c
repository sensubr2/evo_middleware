/*
	slim_i18n_vietnamese.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_VIETNAMESE

/* check character */
static void
SLIM_I18N_CHECKCH_vi_viscii(slim_byte *in_str, slim_int in_len, slim_int *out_type, slim_int *out_num)
{
	slim_int type;
	if (in_len < 1) {
		*out_num = 0;
		return;
	}
	switch (in_str[0]) {
	case 0x02:
	case 0x05:
	case 0x06:
	case 0x14:
	case 0x19:
	case 0x1E:
		type = SLIM_I18NCHAR_TYPE_VI_VISCII;
		break;
	default:
		if (in_str[0] < 0x80) {
			type = slim_i18n_checkch_en_us_ascii(in_str, in_len, out_type);
		} else {
			type = SLIM_I18NCHAR_TYPE_VI_VISCII;
		}
		break;
	}
	*out_type = type;
	*out_num = 1;
}

slim_int
slim_i18n_checkch_vi_viscii(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_vi_viscii(in_str, in_len, out_type, &num);
	return num;
}

slim_int
(slim_i18n_checkch_vi_windows_1258)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	return slim_i18n_checkch_vi_windows_1258(in_str, in_len, out_type);
}


/* get character */
void
slim_i18n_getch_vi_viscii(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_VISCII, SLIM_I18N_CHECKCH_vi_viscii,num);
}

void
(slim_i18n_getch_vi_windows_1258)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_i18n_getch_vi_windows_1258(in_str,in_len,out_char);
}

/* ucs */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ucs_to_viscii_0x00c0_0x00fd[] = {
	0xC0, 0xC1, 0xC2, 0xC3,
	0x00, 0x00, 0x00, 0x00,
	0xC8, 0xC9, 0xCA, 0x00,
	0xCC, 0xCD, 0x00, 0x00,
	0x00, 0x00, 0xD2, 0xD3,
	0xD4, 0xA0, 0x00, 0x00,
	0x00, 0xD9, 0xDA, 0x00,
	0x00, 0xDD, 0x00, 0x00,
	0xE0, 0xE1, 0xE2, 0xE3,
	0x00, 0x00, 0x00, 0x00,
	0xE8, 0xE9, 0xEA, 0x00,
	0xEC, 0xED, 0x00, 0x00,
	0x00, 0x00, 0xF2, 0xF3,
	0xF4, 0xF5, 0x00, 0x00,
	0x00, 0xF9, 0xFA, 0x00,
	0x00, 0xFD
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_ucs_to_viscii_0x1ea0_0x1ef9[] = {
	0x80, 0xD5, 0xC4, 0xE4,
	0x84, 0xA4, 0x85, 0xA5,
	0x86, 0xA6, 0x06, 0xE7,
	0x87, 0xA7, 0x81, 0xA1,
	0x82, 0xA2, 0x02, 0xC6,
	0x05, 0xC7, 0x83, 0xA3,
	0x89, 0xA9, 0xCB, 0xEB,
	0x88, 0xA8, 0x8A, 0xAA,
	0x8B, 0xAB, 0x8C, 0xAC,
	0x8D, 0xAD, 0x8E, 0xAE,
	0x9B, 0xEF, 0x98, 0xB8,
	0x9A, 0xF7, 0x99, 0xF6,
	0x8F, 0xAF, 0x90, 0xB0,
	0x91, 0xB1, 0x92, 0xB2,
	0x93, 0xB5, 0x95, 0xBE,
	0x96, 0xB6, 0x97, 0xB7,
	0xB3, 0xDE, 0x94, 0xFE,
	0x9E, 0xF8, 0x9C, 0xFC,
	0xBA, 0xD1, 0xBB, 0xD7,
	0xBC, 0xD8, 0xFF, 0xE6,
	0xB9, 0xF1, 0x9F, 0xCF,
	0x1E, 0xDC, 0x14, 0xD6,
	0x19, 0xDB
};

void
slim_i18n_convch_vi_ucs2_to_viscii(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int ucs2;
	slim_bool be;
	slim_int type;

	TI18NChar_Init(out_char, SLIM_CHARSET_VISCII);

	if(in_char->fCharSet == SLIM_CHARSET_UCS_2BE)
		be = slim_true;
	else if(in_char->fCharSet == SLIM_CHARSET_UCS_2LE)
		be = slim_false;
	else
		return;

	ucs2 = ((in_char->fChar[be ? 0:1] << 8) & 0xFF00) | (in_char->fChar[be ? 1:0] & 0x00FF);

	out_char->fBytes = 1;
	if (ucs2 < 0x80) {
		switch (ucs2) {
		case 0x02:
		case 0x05:
		case 0x06:
		case 0x14:
		case 0x19:
		case 0x1E:
			out_char->fChar[0] = 0x00;
			break;
		default:
			out_char->fChar[0] = (slim_byte)ucs2;
			break;
		}
	} else if (0x1EA0 <= ucs2 && ucs2 <= 0x1EF9) {
		out_char->fChar[0] = cSlim_ucs_to_viscii_0x1ea0_0x1ef9[ucs2 - 0x1EA0];
	} else if (0x00C0 <= ucs2 && ucs2 <= 0x00FD) {
		out_char->fChar[0] = (slim_byte)cSlim_ucs_to_viscii_0x00c0_0x00fd[ucs2 - 0x00C0];
	} else {
		slim_byte c;
		switch (ucs2) {
		case 0x0102: c = 0xC5; break;
		case 0x0103: c = 0xE5; break;
		case 0x0110: c = 0xD0; break;
		case 0x0111: c = 0xF0; break;
		case 0x0128: c = 0xCE; break;
		case 0x0129: c = 0xEE; break;
		case 0x0168: c = 0x9D; break;
		case 0x0169: c = 0xFB; break;
		case 0x01A0: c = 0xB4; break;
		case 0x01A1: c = 0xBD; break;
		case 0x01AF: c = 0xBF; break;
		case 0x01B0: c = 0xDF; break;
		default: c = 0x00; break;
		}
		out_char->fChar[0] = c;
	}
	if (out_char->fChar[0] == 0x00)
		out_char->fBytes = -1;

	switch (out_char->fChar[0]) {
	case 0x02:
	case 0x05:
	case 0x06:
	case 0x14:
	case 0x19:
	case 0x1E:
		type = SLIM_I18NCHAR_TYPE_VI_VISCII;
		break;
	default:
		if (out_char->fChar[0] >= 0x20 && out_char->fChar[0] < 0x80) {
			type = SLIM_I18NCHAR_TYPE_ASCII;
		} else if (out_char->fChar[0] >= 0x80) {
			type = SLIM_I18NCHAR_TYPE_VI_VISCII;
		} else {
			type = SLIM_I18NCHAR_TYPE_CTRL;
		}
		break;
	}
	out_char->fType = type;
}

void
slim_i18n_convch_ucs_ucs2_to_windows1258(TI18NChar *in_char, TI18NChar *out_char){
	slim_int ucs2;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1258);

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
	else {
		switch (ucs2) {
			/* Windows 1258 0x80-0x9F */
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
		case 0x2039:
			out_char->fChar[0] = 0x8B;
			break;
		case 0x0152:
			out_char->fChar[0] = 0x8C;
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
		case 0x203A:
			out_char->fChar[0] = 0x9B;
			break;
		case 0x0153:
			out_char->fChar[0] = 0x9C;
			break;
		case 0x0178:
			out_char->fChar[0] = 0x9F;
			break;
			/* Special characters of Windows-1258 0xA0-0xFF */
		case 0x0102:
			out_char->fChar[0] = 0xC3;
			break;
		case 0x0300:
			out_char->fChar[0] = 0xCC;
			break;
		case 0x0110:
			out_char->fChar[0] = 0xD0;
			break;
		case 0x0309:
			out_char->fChar[0] = 0xD2;
			break;
		case 0x01A0:
			out_char->fChar[0] = 0xD5;
			break;
		case 0x01AF:
			out_char->fChar[0] = 0xDD;
			break;
		case 0x0303:
			out_char->fChar[0] = 0xDE;
			break;
		case 0x0103:
			out_char->fChar[0] = 0xE3;
			break;
		case 0x0301:
			out_char->fChar[0] = 0xEC;
			break;
		case 0x0111:
			out_char->fChar[0] = 0xF0;
			break;
		case 0x0323:
			out_char->fChar[0] = 0xF2;
			break;
		case 0x01A1:
			out_char->fChar[0] = 0xF5;
			break;
		case 0x01B0:
			out_char->fChar[0] = 0xFD;
			break;
		case 0x20AB:
			out_char->fChar[0] = 0xFE;
			break;
		default:
			if(ucs2 >= 0x00A0 && ucs2 <= 0x00FF) {
				switch (ucs2) {
				case 0xC3:
				case 0xCC:
				case 0xD0:
				case 0xD2:
				case 0xD5:
				case 0xDD:
				case 0xDE:
				case 0xE3:
				case 0xEC:
				case 0xF0:
				case 0xF2:
				case 0xF5:
				case 0xFD:
				case 0xFE:
					out_char->fChar[0] = 0x00;
					break;
				default:
					out_char->fChar[0] = (slim_char)ucs2;
					break;
				}
			}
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

/* VISCII to WINDOWS-1258 table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_viscii_WINDOWS1258[] = {
	/* */ 0xf5, 0x00, 0xdd,

	0xc0, 0xc1, 0xc2, 0x00,
	0x00, 0xc3, 0x00, 0x00,
	0xc8, 0xc9, 0xca, 0x00,
	0x00, 0xcd, 0x00, 0x00,

	0xd0, 0x00, 0x00, 0xd3,
	0xd4, 0x00, 0x00, 0x00,
	0x00, 0xd9, 0xda, 0x00,
	0x00, 0x00, 0x00, 0xfd,

	0xe0, 0xe1, 0xe2, 0x00,
	0x00, 0xe3, 0x00, 0x00,
	0xe8, 0xe9, 0xea, 0x00,
	0x00, 0xed, 0x00, 0x00,

	0xf0, 0x00, 0x00, 0xf3,
	0xf4, 0x00, 0x00, 0x00,
	0x00, 0xf9, 0xfa
};

static void
slim_i18n_convch_vi_viscii_to_windows1258(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_WINDOWS_1258);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		if (in_char->fChar[0] == 0xb4)
			out_char->fChar[0] = 0xd5;
		else if(in_char->fChar[0] >= 0xBD && in_char->fChar[0] < 0xFB)
			out_char->fChar[0] = cSlim_viscii_WINDOWS1258[in_char->fChar[0] - 0xBD];
		else
			out_char->fChar[0] = 0x00;

		if (out_char->fChar[0] == 0x00)
			out_char->fBytes = -1;
		else {
			out_char->fBytes = 1;
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		}
	}
	else{ /* ASCII */
		switch (in_char->fChar[0]) {
		case 0x02:
		case 0x05:
		case 0x06:
		case 0x14:
		case 0x19:
		case 0x1E:
			out_char->fBytes = -1;
			break;
		default:
			*out_char = *in_char;
			break;
		}
	}
}

/* WINDOWS-1258 to VISCII table */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_WINDOWS1258_viscii [] = {
	0xc0, 0xc1, 0xc2, 0xc5,
	0x00, 0x00, 0x00, 0x00,
	0xc8, 0xc9, 0xca, 0x00,
	0x00, 0xcd, 0x00, 0x00,

	0xd0, 0x00, 0x00, 0xd3,
	0xd4, 0xb4, 0x00, 0x00,
	0x00, 0xd9, 0xda, 0x00,
	0x00, 0xbf, 0x00, 0x00,

	0xe0, 0xe1, 0xe2, 0xe5,
	0x00, 0x00, 0x00, 0x00,
	0xe8, 0xe9, 0xea, 0x00,
	0x00, 0xed, 0x00, 0x00,

	0xf0, 0x00, 0x00, 0xf3,
	0xf4, 0xbd, 0x00, 0x00,
	0x00, 0xf9, 0xfa, 0x00,
	0x00, 0xdf, 0x00, 0x00
};

static void
slim_i18n_convch_vi_windows1258_to_viscii(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_VISCII);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		if (in_char->fChar[0] >= 0xC0)
			out_char->fChar[0] = cSlim_WINDOWS1258_viscii[in_char->fChar[0] - 0xC0];
		else
			out_char->fChar[0] = 0x00;

		if (out_char->fChar[0] == 0x00)
			out_char->fBytes = -1;
		else {
			out_char->fBytes = 1;
			out_char->fType = SLIM_I18NCHAR_TYPE_ISO_GR;
		}
	}
	else{ /* ASCII */
		switch (in_char->fChar[0]) {
		case 0x02:
		case 0x05:
		case 0x06:
		case 0x14:
		case 0x19:
		case 0x1E:
			out_char->fBytes = -1;
			break;
		default:
			*out_char = *in_char;
			break;
		}
	}
}

static slim_int
TI18NString_Vietnamese_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	SLIM_ASSERT(in_dest_charset == SLIM_CHARSET_VISCII || in_dest_charset == SLIM_CHARSET_WINDOWS_1258);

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
		if(in_dest_charset == SLIM_CHARSET_VISCII){
			slim_i18n_convch_vi_windows1258_to_viscii(&from_ch, &to_ch);
		}else{
			slim_i18n_convch_vi_viscii_to_windows1258(&from_ch, &to_ch);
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
CharSet_ConvertVietnamese(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_VISCII || in_to_charset == SLIM_CHARSET_WINDOWS_1258);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_VISCII || in_from_charset == SLIM_CHARSET_WINDOWS_1258);	
	
	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Vietnamese_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_VIETNAMESE */
