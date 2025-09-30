/*
	slim_i18n_unicode.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

/* API */

slim_int
CharSet_GuessUniversal(void *in_p, slim_int in_len, slim_bool in_eod, slim_int *out_score)
{
	TI18NChar one_char;
	slim_int valid_utf8_bytes = 0, invalid_utf8_bytes = 0, read_len;
	slim_split_ss ss;

	if(out_score) *out_score = 0;
	/* the first, check BOM */
	slim_i18n_getch_ucs_utf16be(in_p, in_len, &one_char);
	if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM){
		if(out_score) *out_score = 100;
		return SLIM_CHARSET_UTF_16BE;
	}
	slim_i18n_getch_ucs_utf16le(in_p, in_len, &one_char);
	if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM){
		if(out_score) *out_score = 100;
		return SLIM_CHARSET_UTF_16LE;
	}
	/* check BOM encoded by UTF-8 */
	slim_i18n_getch_ucs_utf8(in_p, in_len, &one_char);
	if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM){
		if(out_score) *out_score = 100;
		return SLIM_CHARSET_UTF_8;
	}
	/* check utf16be */
	if(in_len > 2 && ((slim_byte*)in_p)[0] == 0 && ((slim_byte *)in_p)[1]){
		if(out_score) *out_score = 100;
		return SLIM_CHARSET_UTF_16BE;
	}
	/* check utf16le */
	if(in_len > 2 && ((slim_byte*)in_p)[1] == 0 && ((slim_byte *)in_p)[0]){
		if(out_score) *out_score = 100;
		return SLIM_CHARSET_UTF_16LE;
	}

	if (!in_eod)
		return SLIM_CHARSET_UNCERTAIN;

	SLIM_SPLIT_SS_SET(ss, in_p, in_len);
	while(ss.len > 0){
		if (*ss.s < 0x80) {
			SLIM_SS_FORWARD(ss.s, ss.len, 1);
			continue;
		}
		slim_i18n_getch_ucs_utf8(ss.s, ss.len, &one_char);
		read_len = SLIM_ABS(one_char.fBytes);
		if(read_len == 0){
			break;
		}
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		if(one_char.fBytes < 0 && one_char.fType != SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM)
			invalid_utf8_bytes += read_len;
		else if(one_char.fType == SLIM_I18NCHAR_TYPE_UCS_UTF8)
			valid_utf8_bytes += read_len;
	}

	if(valid_utf8_bytes > invalid_utf8_bytes){
		if(out_score)
			*out_score = (valid_utf8_bytes - invalid_utf8_bytes) * 100 / (valid_utf8_bytes + invalid_utf8_bytes);
		return SLIM_CHARSET_UTF_8;
	}

	return SLIM_CHARSET_UNCERTAIN;
}

slim_bool
TI18NChar_ConvertFromUCSPUA(TI18NChar *inout_char, slim_int in_to_chset)
{
	slim_word ucspua;
	slim_int conv_len, read_len;
	slim_byte buf[SLIM_I18NCHAR_MAXBUFLEN];

	if(inout_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA)
		ucspua = slim_i18n_ucs_ucs2_to_int(inout_char);
	else if(inout_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA)
		ucspua = slim_i18n_ucs_ucs4_to_int(inout_char);
	else
		return slim_false;

	conv_len = slimUCSPUAConvCharFromPUACustom(ucspua, buf, in_to_chset);
	if(conv_len < 0)
		return slim_false;
	read_len = TI18NChar_ReadString(inout_char, buf, conv_len, in_to_chset);
	return (read_len > 0 && inout_char->fBytes >= 0);
}

slim_bool
TI18NChar_ConvertToUCSPUA(TI18NChar *inout_char)
{
	slim_int ucspua;
	slim_char buf[2];

	ucspua = slimUCSPUAConvCharToPUACustom(inout_char->fChar, inout_char->fBytes, inout_char->fCharSet);
	if(ucspua < 0)
		return slim_false;

	buf[0] = (slim_char)((ucspua >> 8) & 0x000000FF);
	buf[1] = (slim_char)(ucspua & 0x000000FF);
	slim_i18n_getch_ucs_ucs2be(buf, 2, inout_char);
	return slim_true;
}

#ifdef SLIM_CONFIG_USE_UNICODE_CASE_MAPPING
static void
slim_i18nchar_universal_tolowerorupper_00(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if ((0x41 <= in_lbyte && in_lbyte <= 0x5a) || (0x61 <= in_lbyte && in_lbyte <= 0x7a)
			|| (0xc0 <= in_lbyte && in_lbyte <= 0xff)) {
			if (in_lbyte == 0xff) {
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x78;
			} else if (in_lbyte == 0xf7) {
				/* do nothing */
			} else {
				inout_ch->fChar[1] &= ~(0x20);
			}
		} else {
			if (in_lbyte == 0xb5) { /* MICRO SIGN */
				inout_ch->fChar[0] = 0x03;
				inout_ch->fChar[1] = 0x9c;
			}
		}
	} else {
		if ((0x41 <= in_lbyte && in_lbyte <= 0x5a) || (0x61 <= in_lbyte && in_lbyte <= 0x7a)
			|| (0xc0 <= in_lbyte && in_lbyte <= 0xfe)) {
			if (in_lbyte == 0xdf) { /* LATIN SMALL LETTER SHARP S */
				/* not supprted */
			} else if (in_lbyte == 0xd7) {
				/* do nothing */
			} else {
				inout_ch->fChar[1] |= 0x20;
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_01(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x2f) || (0x32 <= in_lbyte && in_lbyte <= 0x37)
			|| (0x4a <= in_lbyte && in_lbyte <= 0x77) || (0x82 <= in_lbyte && in_lbyte <= 0x85)
			|| (0x98 <= in_lbyte && in_lbyte <= 0x99) || (0xa0 <= in_lbyte && in_lbyte <= 0xa5)
			|| (0xac <= in_lbyte && in_lbyte <= 0xad) || (0xb8 <= in_lbyte && in_lbyte <= 0xb9)
			|| (0xbc <= in_lbyte && in_lbyte <= 0xbd) || (0xde <= in_lbyte && in_lbyte <= 0xef)
			|| (0xf4 <= in_lbyte && in_lbyte <= 0xf5) || (0xf8 <= in_lbyte && in_lbyte <= 0xff)) {
			inout_ch->fChar[1] &= ~(0x01);
		} else if ((0x39 <= in_lbyte && in_lbyte <= 0x48) || (0x79 <= in_lbyte && in_lbyte <= 0x7e)
			|| (0x87 <= in_lbyte && in_lbyte <= 0x88) || (0x8b <= in_lbyte && in_lbyte <= 0x8c)
			|| (0x91 <= in_lbyte && in_lbyte <= 0x92) || (0xa7 <= in_lbyte && in_lbyte <= 0xa8)
			|| (0xaf <= in_lbyte && in_lbyte <= 0xb0) || (0xb3 <= in_lbyte && in_lbyte <= 0xb6)
			|| (0xcd <= in_lbyte && in_lbyte <= 0xdc)) {
			if (in_lbyte % 2) {
				/* do nothing */
			} else {
				inout_ch->fChar[1] -= 0x01;
			}
		} else {
			if (in_lbyte == 0x7f) { /* LATIN SMALL LETTER LONG S */
				inout_ch->fChar[0] = 0x00;
				inout_ch->fChar[1] = 0x53;
			} else if (in_lbyte == 0x80) { /* LATIN CAPITAL LETTER B WITH STROKE */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x43;
			} else if (in_lbyte == 0x95) { /* LATIN CAPITAL LETTER HWAIR */
				inout_ch->fChar[1] = 0xf6;
			} else if (in_lbyte == 0x9a) { /* LATIN CAPITAL LETTER L WITH BAR */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x3d;
			} else if (in_lbyte == 0x9e) { /* LATIN CAPITAL LETTER N WITH LONG RIGHT LEG */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x20;
			} else if (in_lbyte == 0xbf) { /* LATIN CAPITAL LETTER WYNN */
				inout_ch->fChar[1] = 0xf7;
			} else if (in_lbyte == 0xc5) { /* LATIN CAPITAL LETTER D WITH SMALL LETTER Z WITH CARON */
				inout_ch->fChar[1] = 0xc4;
			} else if (in_lbyte == 0xc6) { /* LATIN CAPITAL LETTER DZ WITH CARON */
				inout_ch->fChar[1] = 0xc4;
			} else if (in_lbyte == 0xc8) { /* LATIN CAPITAL LETTER L WITH SMALL LETTER J */
				inout_ch->fChar[1] = 0xc7;
			} else if (in_lbyte == 0xc9) { /* LATIN CAPITAL LETTER LJ */
				inout_ch->fChar[1] = 0xc7;
			} else if (in_lbyte == 0xcb) { /* LATIN CAPITAL LETTER N WITH SMALL LETTER J */
				inout_ch->fChar[1] = 0xca;
			} else if (in_lbyte == 0xcc) { /* LATIN CAPITAL LETTER NJ */
				inout_ch->fChar[1] = 0xca;
			} else if (in_lbyte == 0xdd) { /* LATIN CAPITAL LETTER REVERSED E */
				inout_ch->fChar[1] = 0x8e;
			} else if (in_lbyte == 0xf2) { /* LATIN CAPITAL LETTER D WITH SMALL LETTER Z */
				inout_ch->fChar[1] = 0xf1;
			} else if (in_lbyte == 0xf3) { /* LATIN CAPITAL LETTER DZ */
				inout_ch->fChar[1] = 0xf1;
			} else if (in_lbyte == 0x31) { /* LATIN CAPITAL LETTER I */
				inout_ch->fChar[0] = 0x00;
				inout_ch->fChar[1] = 0x49;
			}
		}
	} else {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x2f) || (0x32 <= in_lbyte && in_lbyte <= 0x37)
			|| (0x4a <= in_lbyte && in_lbyte <= 0x77) || (0x82 <= in_lbyte && in_lbyte <= 0x85)
			|| (0x98 <= in_lbyte && in_lbyte <= 0x99) || (0xa0 <= in_lbyte && in_lbyte <= 0xa5)
			|| (0xac <= in_lbyte && in_lbyte <= 0xad) || (0xb8 <= in_lbyte && in_lbyte <= 0xb9)
			|| (0xbc <= in_lbyte && in_lbyte <= 0xbd) || (0xc8 <= in_lbyte && in_lbyte <= 0xc9)
			|| (0xde <= in_lbyte && in_lbyte <= 0xef) || (0xf2 <= in_lbyte && in_lbyte <= 0xf5)
			|| (0xf8 <= in_lbyte && in_lbyte <= 0xff)) {
			inout_ch->fChar[1] |= 0x01;
		} else if ((0x39 <= in_lbyte && in_lbyte <= 0x48) || (0x79 <= in_lbyte && in_lbyte <= 0x7e)
			|| (0x87 <= in_lbyte && in_lbyte <= 0x88) || (0x8b <= in_lbyte && in_lbyte <= 0x8c)
			|| (0x91 <= in_lbyte && in_lbyte <= 0x92) || (0xa7 <= in_lbyte && in_lbyte <= 0xa8)
			|| (0xaf <= in_lbyte && in_lbyte <= 0xb0) || (0xb3 <= in_lbyte && in_lbyte <= 0xb6)
			|| (0xc5 <= in_lbyte && in_lbyte <= 0xc6) || (0xcb <= in_lbyte && in_lbyte <= 0xdc)) {
			if (in_lbyte % 2) {
				inout_ch->fChar[1] += 0x01;
			}
		} else {
			if (in_lbyte == 0x78) { /* LATIN CAPITAL LETTER Y WITH DIAERESIS */
				inout_ch->fChar[0] = 0x00;
				inout_ch->fChar[1] = 0xff;
			} else if (in_lbyte == 0x30) { /* LATIN CAPITAL LETTER I WITH DOT ABOVE */
				inout_ch->fChar[0] = 0x00;
				inout_ch->fChar[1] = 0x69;
			} else if (in_lbyte == 0x81) { /* LATIN CAPITAL LETTER B WITH HOOK */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x53;
			} else if (in_lbyte == 0x86) { /* LATIN CAPITAL LETTER OPEN O */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x54;
			} else if (in_lbyte == 0x89) { /* LATIN CAPITAL LETTER AFRICAN D */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x56;
			} else if (in_lbyte == 0x8a) { /* LATIN CAPITAL LETTER D WITH HOOK */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x57;
			} else if (in_lbyte == 0x8e) { /* LATIN CAPITAL LETTER REVERSED E */
				inout_ch->fChar[1] = 0xdd;
			} else if (in_lbyte == 0x8f) { /* LATIN CAPITAL LETTER SCHWA */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x59;
			} else if (in_lbyte == 0x90) { /* LATIN CAPITAL LETTER OPEN E */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x5b;
			} else if (in_lbyte == 0x93) { /* LATIN CAPITAL LETTER G WITH HOOK */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x60;
			} else if (in_lbyte == 0x94) { /* LATIN CAPITAL LETTER GAMMA */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x63;
			} else if (in_lbyte == 0x96) { /* LATIN CAPITAL LETTER IOTA */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x69;
			} else if (in_lbyte == 0x97) { /* LATIN CAPITAL LETTER I WITH STROKE */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x68;
			} else if (in_lbyte == 0x9c) { /* LATIN CAPITAL LETTER TURNED M */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x6f;
			} else if (in_lbyte == 0x9d) { /* LATIN CAPITAL LETTER N WITH LEFT HOOK */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x72;
			} else if (in_lbyte == 0x9f) { /* LATIN CAPITAL LETTER O WITH MIDDLE TILDE */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x75;
			} else if (in_lbyte == 0xa6) { /* LATIN LETTER YR */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x80;
			} else if (in_lbyte == 0xa9) { /* LATIN CAPITAL LETTER ESH */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x83;
			} else if (in_lbyte == 0xae) { /* LATIN CAPITAL LETTER T WITH RETROFLEX HOOK */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x88;
			} else if (in_lbyte == 0xb1) { /* LATIN CAPITAL LETTER UPSILON */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x8a;
			} else if (in_lbyte == 0xb2) { /* LATIN CAPITAL LETTER V WITH HOOK */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x8b;
			} else if (in_lbyte == 0xb7) { /* LATIN CAPITAL LETTER EZH */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x92;
			} else if (in_lbyte == 0xc4) { /* LATIN CAPITAL LETTER DZ WITH CARON */
				inout_ch->fChar[1] = 0xc6;
			} else if (in_lbyte == 0xc7) { /* LATIN CAPITAL LETTER LJ */
				inout_ch->fChar[1] = 0xc9;
			} else if (in_lbyte == 0xca) { /* LATIN CAPITAL LETTER NJ */
				inout_ch->fChar[1] = 0xcc;
			} else if (in_lbyte == 0xf1) { /* LATIN CAPITAL LETTER DZ */
				inout_ch->fChar[1] = 0xf3;
			} else if (in_lbyte == 0xf6) { /* LATIN CAPITAL LETTER HWAIR */
				inout_ch->fChar[1] = 0x95;
			} else if (in_lbyte == 0xf7) { /* LATIN CAPITAL LETTER WYNN */
				inout_ch->fChar[1] = 0xbf;
			} else if ((in_lbyte == 0x49) /* LATIN SMALL LETTER N PRECEDED BY APOSTROPHE */
					|| (in_lbyte == 0xf0)) { /* LATIN SMALL LETTER J WITH CARON */
				/* not supprted */
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_02(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x1f) || (0x22 <= in_lbyte && in_lbyte <= 0x33)
			|| (0x46 <= in_lbyte && in_lbyte <= 0x4f) ){
			inout_ch->fChar[1] &= ~(0x01);
		} else if ((0x3b <= in_lbyte && in_lbyte <= 0x3c) || (0x41 <= in_lbyte && in_lbyte <= 0x42)) {
			if (in_lbyte % 2) {
				/* do nothing */
			} else {
				inout_ch->fChar[1] -= 0x01;
			}
		} else {
			if (in_lbyte == 0x53) { /* LATIN CAPITAL LETTER B WITH HOOK */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x81;
			} else if (in_lbyte == 0x54) { /* LATIN CAPITAL LETTER OPEN O */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x86;
			} else if (in_lbyte == 0x56) { /* LATIN CAPITAL LETTER AFRICAN D */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x89;
			} else if (in_lbyte == 0x57) { /* LATIN CAPITAL LETTER D WITH HOOK */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x8a;
			} else if (in_lbyte == 0x59) { /* LATIN CAPITAL LETTER SCHWA */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x8f;
			} else if (in_lbyte == 0x5b) { /* LATIN CAPITAL LETTER OPEN E */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x90;
			} else if (in_lbyte == 0x60) { /* LATIN CAPITAL LETTER G WITH HOOK */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x93;
			} else if (in_lbyte == 0x63) { /* LATIN CAPITAL LETTER GAMMA */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x94;
			} else if (in_lbyte == 0x68) { /* LATIN CAPITAL LETTER I WITH STROKE */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x97;
			} else if (in_lbyte == 0x69) { /* LATIN CAPITAL LETTER IOTA */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x96;
			} else if (in_lbyte == 0x6b) { /* LATIN CAPITAL LETTER L WITH MIDDLE TILDE */
				inout_ch->fChar[0] = 0x2c;
				inout_ch->fChar[1] = 0x62;
			} else if (in_lbyte == 0x6f) { /* LATIN CAPITAL LETTER TURNED M */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x9c;
			} else if (in_lbyte == 0x72) { /* LATIN CAPITAL LETTER N WITH LEFT HOOK */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x9d;
			} else if (in_lbyte == 0x75) { /* LATIN CAPITAL LETTER O WITH MIDDLE TILDE */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x9f;
			} else if (in_lbyte == 0x7d) { /* LATIN CAPITAL LETTER R WITH TAIL */
				inout_ch->fChar[0] = 0x2c;
				inout_ch->fChar[1] = 0x64;
			} else if (in_lbyte == 0x80) { /* LATIN LETTER YR */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0xa6;
			} else if (in_lbyte == 0x83) { /* LATIN CAPITAL LETTER ESH */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0xa9;
			} else if (in_lbyte == 0x88) { /* LATIN CAPITAL LETTER T WITH RETROFLEX HOOK */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0xae;
			} else if (in_lbyte == 0x89) { /* LATIN CAPITAL LETTER U BAR */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x44;
			} else if (in_lbyte == 0x8a) { /* LATIN CAPITAL LETTER UPSILON */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0xb1;
			} else if (in_lbyte == 0x8b) { /* LATIN CAPITAL LETTER V WITH HOOK */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0xb2;
			} else if (in_lbyte == 0x8c) { /* LATIN CAPITAL LETTER TURNED V */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x45;
			} else if (in_lbyte == 0x92) { /* LATIN CAPITAL LETTER EZH */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0xb7;
			}
		}
	} else {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x1f) || (0x22 <= in_lbyte && in_lbyte <= 0x33)
			|| (0x46 <= in_lbyte && in_lbyte <= 0x4f)){
			inout_ch->fChar[1] |= 0x01;
		} else if ((0x3b <= in_lbyte && in_lbyte <= 0x3c) || (0x41 <= in_lbyte && in_lbyte <= 0x42)) {
			if (in_lbyte % 2) {
				inout_ch->fChar[1] += 0x01;
			}
		} else {
			if (in_lbyte == 0x20) { /* LATIN CAPITAL LETTER N WITH LONG RIGHT LEG */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x9e;
			} else if (in_lbyte == 0x3a) { /* LATIN CAPITAL LETTER A WITH STROKE */
				inout_ch->fChar[0] = 0x2c;
				inout_ch->fChar[1] = 0x65;
			} else if (in_lbyte == 0x3d) { /* LATIN CAPITAL LETTER L WITH BAR */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x9a;
			} else if (in_lbyte == 0x3e) { /* LATIN CAPITAL LETTER T WITH DIAGONAL STROKE */
				inout_ch->fChar[0] = 0x2c;
				inout_ch->fChar[1] = 0x66;
			} else if (in_lbyte == 0x43) { /* LATIN CAPITAL LETTER B WITH STROKE */
				inout_ch->fChar[0] = 0x01;
				inout_ch->fChar[1] = 0x80;
			} else if (in_lbyte == 0x44) { /* LATIN CAPITAL LETTER U BAR */
				inout_ch->fChar[1] = 0x89;
			} else if (in_lbyte == 0x45) { /* LATIN CAPITAL LETTER TURNED V */
				inout_ch->fChar[1] = 0x8c;
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_03(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if ((0xd8 <= in_lbyte && in_lbyte <= 0xef) || (0xfa <= in_lbyte && in_lbyte <= 0xfb)) {
			inout_ch->fChar[1] &= ~(0x01);
		} else if ((0x91 <= in_lbyte && in_lbyte <= 0xab) || (0xb1 <= in_lbyte && in_lbyte <= 0xcb)) {
			if (0xb1 <= in_lbyte && in_lbyte <= 0xbf) {
				inout_ch->fChar[1] &= ~(0x20);
			} else if (0xc0 <= in_lbyte && in_lbyte <= 0xcb && in_lbyte != 0xc2) {
				inout_ch->fChar[1] -= 0x20;
			} else if (in_lbyte == 0xc2) { /* GREEK CAPITAL LETTER OMICRON WITH TONOS */
				inout_ch->fChar[1] = 0xa3;
			}
		} else {
			if (in_lbyte == 0x45) { /* COMBINING GREEK YPOGEGRAMMENI */
				inout_ch->fChar[1] = 0x99;
			} else if (in_lbyte == 0x7b) { /* GREEK CAPITAL REVERSED LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0xfd;
			} else if (in_lbyte == 0x7c) { /* GREEK CAPITAL DOTTED LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0xfe;
			} else if (in_lbyte == 0x7d) { /* GREEK CAPITAL REVERSED DOTTED LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0xff;
			} else if (in_lbyte == 0xac) { /* GREEK CAPITAL LETTER ALPHA WITH TONOS */
				inout_ch->fChar[1] = 0x86;
			} else if (in_lbyte == 0xad) { /* GREEK CAPITAL LETTER EPSILON WITH TONOS */
				inout_ch->fChar[1] = 0x88;
			} else if (in_lbyte == 0xae) { /* GREEK CAPITAL LETTER ETA WITH TONOS */
				inout_ch->fChar[1] = 0x89;
			} else if (in_lbyte == 0xaf) { /* GREEK CAPITAL LETTER IOTA WITH TONOS */
				inout_ch->fChar[1] = 0x8a;
			} else if (in_lbyte == 0xcc) { /* GREEK CAPITAL LETTER OMICRON WITH TONOS */
				inout_ch->fChar[1] = 0x8c;
			} else if (in_lbyte == 0xcd) { /* GREEK CAPITAL LETTER UPSILON WITH TONOS */
				inout_ch->fChar[1] = 0x8e;
			} else if (in_lbyte == 0xce) { /* GREEK CAPITAL LETTER OMEGA WITH TONOS */
				inout_ch->fChar[1] = 0x8f;
			} else if (in_lbyte == 0xd0) { /* GREEK BETA SYMBOL */
				inout_ch->fChar[1] = 0x92;
			} else if (in_lbyte == 0xd1) { /* GREEK THETA SYMBOL */
				inout_ch->fChar[1] = 0x98;
			} else if (in_lbyte == 0xd5) { /* GREEK PHI SYMBOL */
				inout_ch->fChar[1] = 0xa6;
			} else if (in_lbyte == 0xd6) { /* GREEK PI SYMBOL */
				inout_ch->fChar[1] = 0xa0;
			} else if (in_lbyte == 0xf0) { /* GREEK KAPPA SYMBOL */
				inout_ch->fChar[1] = 0x9a;
			} else if (in_lbyte == 0xf1) { /* GREEK RHO SYMBOL */
				inout_ch->fChar[1] = 0xa1;
			} else if (in_lbyte == 0xf2) { /* GREEK CAPITAL LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0xf9;
			} else if (in_lbyte == 0xf5) { /* GREEK LUNATE EPSILON SYMBOL */
				inout_ch->fChar[1] = 0x95;
			} else if (in_lbyte == 0xf8) { /* GREEK CAPITAL LETTER SHO */
				inout_ch->fChar[1] = 0xf7;
			}

		}
	} else {
		if ((0xd8 <= in_lbyte && in_lbyte <= 0xef) || (0xfa <= in_lbyte && in_lbyte <= 0xfb)) {
			inout_ch->fChar[1] |= 0x01;
		} else if ((0x91 <= in_lbyte && in_lbyte <= 0xab) || (0xb1 <= in_lbyte && in_lbyte <= 0xcb)) {
			if (0x91 <= in_lbyte && in_lbyte <= 0x9f) {
				inout_ch->fChar[1] |= 0x20;
			} else if ((0xa0 <= in_lbyte && in_lbyte <= 0xab) && in_lbyte != 0xa2) {
				inout_ch->fChar[1] += 0x20;
			}
		} else {
			if (in_lbyte == 0x86) { /* GREEK CAPITAL LETTER ALPHA WITH TONOS */
				inout_ch->fChar[1] = 0xac;
			} else if (in_lbyte == 0x88) { /* GREEK CAPITAL LETTER EPSILON WITH TONOS */
				inout_ch->fChar[1] = 0xad;
			} else if (in_lbyte == 0x89) { /* GREEK CAPITAL LETTER ETA WITH TONOS */
				inout_ch->fChar[1] = 0xae;
			} else if (in_lbyte == 0x8a) { /* GREEK CAPITAL LETTER IOTA WITH TONOS */
				inout_ch->fChar[1] = 0xaf;
			} else if (in_lbyte == 0x8c) { /* GREEK CAPITAL LETTER OMICRON WITH TONOS */
				inout_ch->fChar[1] = 0xcc;
			} else if (in_lbyte == 0x8e) { /* GREEK CAPITAL LETTER UPSILON WITH TONOS */
				inout_ch->fChar[1] = 0xcd;
			} else if (in_lbyte == 0x8f) { /* GREEK CAPITAL LETTER OMEGA WITH TONOS */
				inout_ch->fChar[1] = 0xce;
			} else if (in_lbyte == 0xf4) { /* GREEK CAPITAL THETA SYMBOL */
				inout_ch->fChar[1] = 0xb8;
			} else if (in_lbyte == 0xf7) { /* GREEK CAPITAL LETTER SHO */
				inout_ch->fChar[1] = 0xf8;
			} else if (in_lbyte == 0xf9) { /* GREEK CAPITAL LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0xf2;
			} else if (in_lbyte == 0xfd) { /* GREEK CAPITAL REVERSED LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0x7b;
			} else if (in_lbyte == 0xfe) { /* GREEK CAPITAL DOTTED LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0x7c;
			} else if (in_lbyte == 0xff) { /* GREEK CAPITAL REVERSED DOTTED LUNATE SIGMA SYMBOL */
				inout_ch->fChar[1] = 0x7d;
			} else if ((in_lbyte == 0x90) /* GREEK SMALL LETTER IOTA WITH DIALYTIKA AND TONOS */
				|| (in_lbyte == 0xb0)) { /* GREEK SMALL LETTER UPSILON WITH DIALYTIKA AND TONOS */
				/* not supprted */
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_04(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if(0x00 <= in_lbyte && in_lbyte <= 0x5f) {
			if (0x50 <= in_lbyte && in_lbyte <= 0x5f) {
				inout_ch->fChar[1] -= 0x50;
			} else if (0x30 <= in_lbyte && in_lbyte <= 0x4f) {
				inout_ch->fChar[1] -= 0x20;
			}
		} else if ((0x60 <= in_lbyte && in_lbyte <= 0x81) || (0x8a <= in_lbyte && in_lbyte <= 0xbf)
			|| (0xd0 <= in_lbyte && in_lbyte <= 0xff)) {
			inout_ch->fChar[1] &= ~(0x01);
		} else if (0xc1 <= in_lbyte && in_lbyte <= 0xce) {
			if (in_lbyte % 2) {
				/* do nothing */
			} else {
				inout_ch->fChar[1] -= 0x01;
			}
		} else {
			if (in_lbyte == 0xcf) { /* CYRILLIC LETTER PALOCHKA */
				inout_ch->fChar[1] = 0xc0;
			}
		}
	} else {
		if(0x00 <= in_lbyte && in_lbyte <= 0x5f) {
			if (0x00 <= in_lbyte && in_lbyte <= 0x0f) {
				inout_ch->fChar[1] += 0x50;
			} else if (0x10 <= in_lbyte && in_lbyte <= 0x2f) {
				inout_ch->fChar[1] += 0x20;
			}
		} else if ((0x60 <= in_lbyte && in_lbyte <= 0x81) || (0x8a <= in_lbyte && in_lbyte <= 0xbf)
			|| (0xd0 <= in_lbyte && in_lbyte <= 0xff)) {
			inout_ch->fChar[1] |= 0x01;
		} else if (0xc1 <= in_lbyte && in_lbyte <= 0xce) {
			if (in_lbyte % 2) {
				inout_ch->fChar[1] += 0x01;
			}
		} else {
			if (in_lbyte == 0xc0) { /* CYRILLIC LETTER PALOCHKA */
				inout_ch->fChar[1] = 0xcf;
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_05(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (0x00 <= in_lbyte && in_lbyte <= 0x13) {
			inout_ch->fChar[1] &= ~(0x01);
		} else if (0x31 <= in_lbyte && in_lbyte <= 0x86) {
			if (0x61 <= in_lbyte && in_lbyte <= 0x86) {
				inout_ch->fChar[1] -= 0x30;
			}
		}
	} else {
		if (0x00 <= in_lbyte && in_lbyte <= 0x13) {
			inout_ch->fChar[1] |= 0x01;
		} else if (0x31 <= in_lbyte && in_lbyte <= 0x86) {
			if (0x31 <= in_lbyte && in_lbyte <= 0x56) {
				inout_ch->fChar[1] += 0x30;
			}
		} else {
			if (in_lbyte == 0x87) { /* ARMENIAN SMALL LIGATURE ECH YIWN */
				/* not supprted */
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_10(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		/* do nothing */
	} else {
		if (0xa0 <= in_lbyte && in_lbyte <= 0xc5) {
			inout_ch->fChar[0] = 0x2d;
			inout_ch->fChar[1] -= 0xa0;
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_1d(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (in_lbyte == 0x7d) {
			inout_ch->fChar[0] = 0x2c;
			inout_ch->fChar[1] = 0x63;
		}
	} else {
		/* do nothing */
	}
}

static void
slim_i18nchar_universal_tolowerorupper_1e(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x95)
			|| (0xa0 <= in_lbyte && in_lbyte <= 0xf9)) {
			inout_ch->fChar[1] &= ~(0x01);
		} else {
			if (in_lbyte == 0x9b) { /* LATIN SMALL LETTER LONG S WITH DOT ABOVE */
				inout_ch->fChar[1] = 0x60;
			}
		}
	} else {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x95) || (0xa0 <= in_lbyte && in_lbyte <= 0xf9)) {
			inout_ch->fChar[1] |= 0x01;
		} else {
			/* not supprted */
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_1f(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x15) || (0x18 <= in_lbyte && in_lbyte <= 0x1d)
			|| (0x20 <= in_lbyte && in_lbyte <= 0x45) || (0x48 <= in_lbyte && in_lbyte <= 0x4d)
			|| (in_lbyte == 0x51) || (in_lbyte == 0x53) || (in_lbyte == 0x55) || (in_lbyte == 0x57)
			|| (in_lbyte == 0x59) || (in_lbyte == 0x5b) || (in_lbyte == 0x5d) || (in_lbyte == 0x5f)
			|| (0x60 <= in_lbyte && in_lbyte <= 0x6f) || (0x80 <= in_lbyte && in_lbyte <= 0xaf)
			|| (in_lbyte == 0xb0) || (in_lbyte == 0xb1) || (in_lbyte == 0xb8) || (in_lbyte == 0xb9)
			|| (in_lbyte == 0xd0) || (in_lbyte == 0xd1) || (in_lbyte == 0xd8) || (in_lbyte == 0xd9)
			|| (in_lbyte == 0xe0) || (in_lbyte == 0xe1) || (in_lbyte == 0xe8) || (in_lbyte == 0xe9)) {
			inout_ch->fChar[1] |= 0x08;
		} else {
			if (in_lbyte == 0x70) { /* GREEK CAPITAL LETTER ALPHA WITH VARIA */
				inout_ch->fChar[1] = 0xba;
			} else if (in_lbyte == 0x71) { /* GREEK CAPITAL LETTER ALPHA WITH OXIA */
				inout_ch->fChar[1] = 0xbb;
			} else if (in_lbyte == 0x72) { /* GREEK CAPITAL LETTER EPSILON WITH VARIA */
				inout_ch->fChar[1] = 0xc8;
			} else if (in_lbyte == 0x73) { /* GREEK CAPITAL LETTER EPSILON WITH OXIA */
				inout_ch->fChar[1] = 0xc9;
			} else if (in_lbyte == 0x74) { /* GREEK CAPITAL LETTER ETA WITH VARIA */
				inout_ch->fChar[1] = 0xca;
			} else if (in_lbyte == 0x75) { /* GREEK CAPITAL LETTER ETA WITH OXIA */
				inout_ch->fChar[1] = 0xcb;
			} else if (in_lbyte == 0x76) { /* GREEK CAPITAL LETTER IOTA WITH VARIA */
				inout_ch->fChar[1] = 0xda;
			} else if (in_lbyte == 0x77) { /* GREEK CAPITAL LETTER IOTA WITH OXIA */
				inout_ch->fChar[1] = 0xdb;
			} else if (in_lbyte == 0x78) { /* GREEK CAPITAL LETTER OMICRON WITH VARIA */
				inout_ch->fChar[1] = 0xf8;
			} else if (in_lbyte == 0x79) { /* GREEK CAPITAL LETTER OMICRON WITH OXIA */
				inout_ch->fChar[1] = 0xf9;
			} else if (in_lbyte == 0x7a) { /* GREEK CAPITAL LETTER UPSILON WITH VARIA */
				inout_ch->fChar[1] = 0xea;
			} else if (in_lbyte == 0x7b) { /* GREEK CAPITAL LETTER UPSILON WITH OXIA */
				inout_ch->fChar[1] = 0xeb;
			} else if (in_lbyte == 0x7c) { /* GREEK CAPITAL LETTER OMEGA WITH VARIA */
				inout_ch->fChar[1] = 0xfa;
			} else if (in_lbyte == 0x7d) { /* GREEK CAPITAL LETTER OMEGA WITH OXIA */
				inout_ch->fChar[1] = 0xfb;
			} else if (in_lbyte == 0xb3) { /* GREEK CAPITAL LETTER ALPHA WITH PROSGEGRAMMENI */
				inout_ch->fChar[1] = 0xbc;
			} else if (in_lbyte == 0xbe) { /* GREEK PROSGEGRAMMENI */
				inout_ch->fChar[0] = 0x03;
				inout_ch->fChar[1] = 0x99;
			} else if (in_lbyte == 0xc3) { /* GREEK CAPITAL LETTER ETA WITH PROSGEGRAMMENI */
				inout_ch->fChar[1] = 0xcc;
			} else if (in_lbyte == 0xe5) { /* GREEK CAPITAL LETTER RHO WITH DASIA */
				inout_ch->fChar[1] = 0xec;
			} else if (in_lbyte == 0xf3) { /* GREEK CAPITAL LETTER OMEGA WITH PROSGEGRAMMENI */
				inout_ch->fChar[1] = 0xfc;
			} else if ((0xba <= in_lbyte && in_lbyte <= 0xbc) || (in_lbyte == 0xbe)
				|| (0xc8 <= in_lbyte && in_lbyte <= 0xcc) || (0xda <= in_lbyte && in_lbyte <= 0xdb)
				|| (0xea <= in_lbyte && in_lbyte <= 0xec) || (0xf8 <= in_lbyte && in_lbyte <= 0xfc)) {
				/* do nothing */
			}
		}
	} else {
		if ((0x00 <= in_lbyte && in_lbyte <= 0x15) || (0x18 <= in_lbyte && in_lbyte <= 0x1d)
			|| (0x20 <= in_lbyte && in_lbyte <= 0x45) || (0x48 <= in_lbyte && in_lbyte <= 0x4d)
			|| (in_lbyte == 0x51) || (in_lbyte == 0x53) || (in_lbyte == 0x55) || (in_lbyte == 0x57)
			|| (in_lbyte == 0x59) || (in_lbyte == 0x5b) || (in_lbyte == 0x5d) || (in_lbyte == 0x5f)
			|| (0x60 <= in_lbyte && in_lbyte <= 0x6f) || (0x80 <= in_lbyte && in_lbyte <= 0xaf)
			|| (in_lbyte == 0xb0) || (in_lbyte == 0xb1) || (in_lbyte == 0xb8) || (in_lbyte == 0xb9)
			|| (in_lbyte == 0xd0) || (in_lbyte == 0xd1) || (in_lbyte == 0xd8) || (in_lbyte == 0xd9)
			|| (in_lbyte == 0xe0) || (in_lbyte == 0xe1) || (in_lbyte == 0xe8) || (in_lbyte == 0xe9)) {
			inout_ch->fChar[1] &= ~(0x08);
		} else {
			if (in_lbyte == 0xba) { /* GREEK CAPITAL LETTER ALPHA WITH VARIA */
				inout_ch->fChar[1] = 0x70;
			} else if (in_lbyte == 0xbb) { /* GREEK CAPITAL LETTER ALPHA WITH OXIA */
				inout_ch->fChar[1] = 0x71;
			} else if (in_lbyte == 0xbc) { /* GREEK CAPITAL LETTER ALPHA WITH PROSGEGRAMMENI */
				inout_ch->fChar[1] = 0xb3;
			} else if (in_lbyte == 0xc8) { /* GREEK CAPITAL LETTER EPSILON WITH VARIA */
				inout_ch->fChar[1] = 0x72;
			} else if (in_lbyte == 0xc9) { /* GREEK CAPITAL LETTER EPSILON WITH OXIA */
				inout_ch->fChar[1] = 0x73;
			} else if (in_lbyte == 0xca) { /* GREEK CAPITAL LETTER ETA WITH VARIA */
				inout_ch->fChar[1] = 0x74;
			} else if (in_lbyte == 0xcb) { /* GREEK CAPITAL LETTER ETA WITH OXIA */
				inout_ch->fChar[1] = 0x75;
			} else if (in_lbyte == 0xcc) { /* GREEK CAPITAL LETTER ETA WITH PROSGEGRAMMENI */
				inout_ch->fChar[1] = 0xc3;
			} else if (in_lbyte == 0xda) { /* GREEK CAPITAL LETTER IOTA WITH VARIA */
				inout_ch->fChar[1] = 0x76;
			} else if (in_lbyte == 0xdb) { /* GREEK CAPITAL LETTER IOTA WITH OXIA */
				inout_ch->fChar[1] = 0x77;
			} else if (in_lbyte == 0xea) { /* GREEK CAPITAL LETTER UPSILON WITH VARIA */
				inout_ch->fChar[1] = 0x7a;
			} else if (in_lbyte == 0xeb) { /* GREEK CAPITAL LETTER UPSILON WITH OXIA */
				inout_ch->fChar[1] = 0x7b;
			} else if (in_lbyte == 0xec) { /* GREEK CAPITAL LETTER RHO WITH DASIA */
				inout_ch->fChar[1] = 0xe5;
			} else if (in_lbyte == 0xf8) { /* GREEK CAPITAL LETTER OMICRON WITH VARIA */
				inout_ch->fChar[1] = 0x78;
			} else if (in_lbyte == 0xf9) { /* GREEK CAPITAL LETTER OMICRON WITH OXIA */
				inout_ch->fChar[1] = 0x79;
			} else if (in_lbyte == 0xfa) { /* GREEK CAPITAL LETTER OMEGA WITH VARIA */
				inout_ch->fChar[1] = 0x7c;
			} else if (in_lbyte == 0xfb) { /* GREEK CAPITAL LETTER OMEGA WITH OXIA */
				inout_ch->fChar[1] = 0x7d;
			} else if (in_lbyte == 0xfc) { /* GREEK CAPITAL LETTER OMEGA WITH PROSGEGRAMMENI */
				inout_ch->fChar[1] = 0xf3;
			} else if ((0x70 <= in_lbyte && in_lbyte <= 0x7d) || (in_lbyte == 0xb3)
				|| (in_lbyte == 0xc3) || (in_lbyte == 0xe5) || (in_lbyte == 0xf3)){
				/* do nothing */
			} else if ((0x50 <= in_lbyte && in_lbyte <= 0x56) || (0x80 <= in_lbyte && in_lbyte <= 0x87)
				|| (0x90 <= in_lbyte && in_lbyte <= 0x97) || (0xa0 <= in_lbyte && in_lbyte <= 0xa7)
				|| (0xc2 <= in_lbyte && in_lbyte <= 0xc7) || (0xd2 <= in_lbyte && in_lbyte <= 0xd7)
				|| (0xe2 <= in_lbyte && in_lbyte <= 0xe7) || (0xf2 <= in_lbyte && in_lbyte <= 0xf7)) {
				/* no supported */
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_21(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (0x70 <= in_lbyte && in_lbyte <= 0x7f) {
			inout_ch->fChar[1] &= ~(0x10);
		} else {
			if (in_lbyte == 0x4e) { /* TURNED CAPITAL F */
				inout_ch->fChar[1] = 0x32;
			} else if (in_lbyte == 0x84) { /* ROMAN NUMERAL REVERSED ONE HUNDRED */
				inout_ch->fChar[1] = 0x83;
			}
		}
	} else {
		if (0x60 <= in_lbyte && in_lbyte <= 0x6f) {
			inout_ch->fChar[1] |= 0x10;
		} else {
			if (in_lbyte == 0x26) { /* OHM SIGN */
				inout_ch->fChar[0] = 0x03;
				inout_ch->fChar[1] = 0xc9;
			} else if (in_lbyte == 0x2a) { /* KELVIN SIGN */
				inout_ch->fChar[0] = 0x00;
				inout_ch->fChar[1] = 0x6b;
			} else if (in_lbyte == 0x2b) { /* ANGSTROM SIGN */
				inout_ch->fChar[0] = 0x00;
				inout_ch->fChar[1] = 0xe5;
			} else if (in_lbyte == 0x32) { /* TURNED CAPITAL F */
				inout_ch->fChar[1] = 0x4e;
			} else if (in_lbyte == 0x83) { /* ROMAN NUMERAL REVERSED ONE HUNDRED */
				inout_ch->fChar[1] = 0x84;
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_24(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (0xd0 <= in_lbyte && in_lbyte <= 0xe9) {
			inout_ch->fChar[1] -= 0x1a;
		}
	} else {
		if (0xb6 <= in_lbyte && in_lbyte <= 0xcf) {
			inout_ch->fChar[1] += 0x1a;
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_2c(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (0x00 <= in_lbyte && in_lbyte <= 0x5e) {
			if (0x30 <= in_lbyte && in_lbyte <= 0x5e) {
				inout_ch->fChar[1] -= 0x30;
			}
		} else if ((0x60 <= in_lbyte && in_lbyte <= 0x61) || (0x80 <= in_lbyte && in_lbyte <= 0xe3)) {
			inout_ch->fChar[1] &= ~(0x01);
		} else if ((0x67 <= in_lbyte && in_lbyte <= 0x6c) || (0x75 <= in_lbyte && in_lbyte <= 0x76)) {
			if (in_lbyte % 2) {
				/* do nothing */
			} else {
				inout_ch->fChar[1] -= 0x01;
			}
		} else {
			if (in_lbyte == 0x65) { /* LATIN CAPITAL LETTER A WITH STROKE */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x3a;
			} else if (in_lbyte == 0x66) { /* LATIN CAPITAL LETTER T WITH DIAGONAL STROKE */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x3e;
			}
		}
	} else {
		if (0x00 <= in_lbyte && in_lbyte <= 0x5e) {
			if (0x00 <= in_lbyte && in_lbyte <= 0x2e) {
				inout_ch->fChar[1] += 0x30;
			}
		} else if ((0x60 <= in_lbyte && in_lbyte <= 0x61) || (0x80 <= in_lbyte && in_lbyte <= 0xe3)) {
			inout_ch->fChar[1] |= 0x01;
		} else if ((0x67 <= in_lbyte && in_lbyte <= 0x6c) || (0x75 <= in_lbyte && in_lbyte <= 0x76)) {
			if (in_lbyte % 2) {
				inout_ch->fChar[1] += 0x01;
			}
		} else {
			if (in_lbyte == 0x62) { /* LATIN CAPITAL LETTER L WITH MIDDLE TILDE */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x6b;
			} else if (in_lbyte == 0x63) { /* LATIN CAPITAL LETTER P WITH STROKE */
				inout_ch->fChar[0] = 0x1d;
				inout_ch->fChar[1] = 0x7d;
			} else if (in_lbyte == 0x64) { /* LATIN CAPITAL LETTER R WITH TAIL */
				inout_ch->fChar[0] = 0x02;
				inout_ch->fChar[1] = 0x7d;
			}
		}
	}
}

static void
slim_i18nchar_universal_tolowerorupper_2d(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (0x00 <= in_lbyte && in_lbyte <= 0x25) {
			inout_ch->fChar[0] = 0x10;
			inout_ch->fChar[1] += 0xa0;
		}
	} else {
		/* do nothing */
	}
}

static void
slim_i18nchar_universal_tolowerorupper_ff(TI18NChar *inout_ch, slim_bool in_upper, slim_int in_lbyte)
{
	if (in_upper) {
		if (0x41 <= in_lbyte && in_lbyte <= 0x5a) {
			inout_ch->fChar[1] -= 0x20;
		}
	} else {
		if (0x21 <= in_lbyte && in_lbyte <= 0x3a) {
			inout_ch->fChar[1] += 0x20;
		}
	}
}

void
TI18NChar_Universal_ToLowerOrUpper(TI18NChar *inout_ch, slim_bool in_upper)
{
	slim_int chset;
	TI18NChar one_ch;
	slim_int c0, c1;

	chset = inout_ch->fCharSet;
	one_ch = *inout_ch;
	if (!TI18NChar_Convert(&one_ch, SLIM_CHARSET_UCS_2BE)) {
		SLIM_TRACE();
		return;
	}
	SLIM_ASSERT(one_ch.fBytes == 2);

	c0 = one_ch.fChar[0];
	c1 = one_ch.fChar[1];

	switch (c0) {
		case 0x00:
			slim_i18nchar_universal_tolowerorupper_00( &one_ch, in_upper, c1 );
			break;
		case 0x01:
			slim_i18nchar_universal_tolowerorupper_01( &one_ch, in_upper, c1 );
			break;
		case 0x02:
			slim_i18nchar_universal_tolowerorupper_02( &one_ch, in_upper, c1 );
			break;
		case 0x03:
			slim_i18nchar_universal_tolowerorupper_03( &one_ch, in_upper, c1 );
			break;
		case 0x04:
			slim_i18nchar_universal_tolowerorupper_04( &one_ch, in_upper, c1 );
			break;
		case 0x05:
			slim_i18nchar_universal_tolowerorupper_05( &one_ch, in_upper, c1 );
			break;
		case 0x10:
			slim_i18nchar_universal_tolowerorupper_10( &one_ch, in_upper, c1 );
			break;
		case 0x1d:
			slim_i18nchar_universal_tolowerorupper_1d( &one_ch, in_upper, c1 );
			break;
		case 0x1e:
			slim_i18nchar_universal_tolowerorupper_1e( &one_ch, in_upper, c1 );
			break;
		case 0x1f:
			slim_i18nchar_universal_tolowerorupper_1f( &one_ch, in_upper, c1 );
			break;
		case 0x21:
			slim_i18nchar_universal_tolowerorupper_21( &one_ch, in_upper, c1 );
			break;
		case 0x24:
			slim_i18nchar_universal_tolowerorupper_24( &one_ch, in_upper, c1 );
			break;
		case 0x2c:
			slim_i18nchar_universal_tolowerorupper_2c( &one_ch, in_upper, c1 );
			break;
		case 0x2d:
			slim_i18nchar_universal_tolowerorupper_2d( &one_ch, in_upper, c1 );
			break;
		case 0xff:
			slim_i18nchar_universal_tolowerorupper_ff( &one_ch, in_upper, c1 );
			break;
		default:
			/* do nothing */
			break;
	}

	if (c0 != one_ch.fChar[0] || c1 != one_ch.fChar[1]) {
		/* The character is changed */
		if (TI18NChar_Convert(&one_ch, chset)) {
			SLIM_ASSERT(one_ch.fBytes > 0);
			*inout_ch = one_ch;
		}
	}
}
#endif /* SLIM_CONFIG_USE_UNICODE_CASE_MAPPING */

#define slim_i18n_char_type_is_ucs_bom(i18nch)\
	((i18nch.fType == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM) ||\
	 (i18nch.fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM) ||\
	 (i18nch.fType == SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM))

slim_int
CharSet_ConvertUniversal(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	slim_split_ss ss;
	slim_int read_len, write_len = 0, num;
	slim_byte *write_ptr = out_p;
	slim_bool is_be = slim_true;
	TI18NChar from_ch, to_ch, medi_ch;

	SLIM_ASSERT(CharSetInfo_GetLangSet(in_from_charset) == SLIM_I18N_LANGSET_UNIVERSAL);
	SLIM_ASSERT(CharSetInfo_GetLangSet(in_to_charset) == SLIM_I18N_LANGSET_UNIVERSAL);

	if(in_from_charset == in_to_charset)
		return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_to_charset);

	if(in_to_charset == SLIM_CHARSET_UCS_4LE)
		is_be = slim_false;

	if(TCharSetInfo_DoesUseISO2022(CharSetInfo_IDToInfo(in_from_charset))){
		/* this should not be happened */
		return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_to_charset);
	}
		
	ss = *inout_ss;
	while(ss.len > 0){
		TI18NChar_FastReadString(&from_ch, ss.s, ss.len, in_from_charset, &read_len);
		if(from_ch.fCharSet == SLIM_CHARSET_UNKNOWN)
			return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_to_charset);

		if(read_len == 0) /* too short to get */
			break;
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		if(from_ch.fBytes < 0 && !slim_i18n_char_type_is_ucs_bom(from_ch)){ /* illegal byte sequence */
			continue;
		}

		switch(in_from_charset){
		case SLIM_CHARSET_UTF_8:
			slim_i18n_convch_ucs_utf8_to_ucs4(&from_ch, &medi_ch, is_be);
			break;
		case SLIM_CHARSET_UTF_16BE:
		case SLIM_CHARSET_UTF_16LE:
			slim_i18n_convch_ucs_utf16_to_ucs4(&from_ch, &medi_ch, is_be);
			break;
		case SLIM_CHARSET_UCS_2BE:
		case SLIM_CHARSET_UCS_2LE:
			slim_i18n_convch_ucs_ucs2_to_ucs4(&from_ch, &medi_ch, is_be);
			break;
		case SLIM_CHARSET_UCS_4BE:
		case SLIM_CHARSET_UCS_4LE:
			medi_ch = from_ch;
			if((in_from_charset == SLIM_CHARSET_UCS_4BE && !is_be)
			   || (in_from_charset == SLIM_CHARSET_UCS_4LE && is_be)){
				medi_ch.fChar[0] = from_ch.fChar[3];
				medi_ch.fChar[1] = from_ch.fChar[2];
				medi_ch.fChar[2] = from_ch.fChar[1];
				medi_ch.fChar[3] = from_ch.fChar[0];
			}
			break;
		default:
			return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_to_charset);
		}
		if(medi_ch.fBytes < 1 && !slim_i18n_char_type_is_ucs_bom(medi_ch)){
			to_ch = medi_ch;
		}else{
			switch(in_to_charset){
			case SLIM_CHARSET_UTF_8:
				slim_i18n_convch_ucs_ucs4_to_utf8(&medi_ch, &to_ch);
				break;
			case SLIM_CHARSET_UCS_4BE:
			case SLIM_CHARSET_UCS_4LE:
				to_ch = medi_ch;
				break;
			case SLIM_CHARSET_UCS_2BE:
			case SLIM_CHARSET_UCS_2LE:
				slim_i18n_convch_ucs_ucs4_to_ucs2(&medi_ch, &to_ch, (in_to_charset == SLIM_CHARSET_UCS_2BE));
				break;
			case SLIM_CHARSET_UTF_16BE:
			case SLIM_CHARSET_UTF_16LE:
				/* Ugh! convert surrogate pair */
				slim_i18n_convch_ucs_ucs4_to_ucs2(&medi_ch, &to_ch, (in_to_charset == SLIM_CHARSET_UTF_16BE));
				break;
			default:
				return CharSet_Convert_SelfToSelf(out_p, inout_ss, in_to_charset);
			}
		}
		if(to_ch.fBytes < 1 && !slim_i18n_char_type_is_ucs_bom(to_ch)){
			continue;
		}
		SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &to_ch, num);
		write_len += to_ch.fBytes;
	}

	inout_ss->len -= ss.len;
	return write_len;
}


/* convch */

#define slim_i18n_ucs_ucs4_n_to_utf8_0(ucs4, n, mask, bit) ((slim_byte)((((ucs4) >> (6*(n))) & (mask)) | (bit)))
#define slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, n) slim_i18n_ucs_ucs4_n_to_utf8_0((ucs4), (n), 0x3F, 0x80)

void
slim_i18n_convch_ucs_ucs4_to_utf8(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_word ucs4;
	slim_bool be;

	TI18NChar_Init(out_char, SLIM_CHARSET_UTF_8);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4 &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA)
		return;

	be = (in_char->fCharSet == SLIM_CHARSET_UCS_4BE);
	ucs4 = (in_char->fChar[be?0:3] << 24)
		| (in_char->fChar[be?1:2] << 16)
		| (in_char->fChar[be?2:1] << 8)
		| (in_char->fChar[be?3:0]);

	if(ucs4 < 0x080){
		out_char->fType = ucs4 < 0x20 ? SLIM_I18NCHAR_TYPE_CTRL : SLIM_I18NCHAR_TYPE_ASCII;
		out_char->fChar[0] = (slim_byte)ucs4;
		out_char->fBytes = 1;
		return;
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UTF8;
	if(ucs4 < 0x0800){
		out_char->fChar[0] = slim_i18n_ucs_ucs4_n_to_utf8_0(ucs4, 1, 0x1F, 0xC0);
		out_char->fChar[1] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 0);
		out_char->fSubType = 2;
		out_char->fBytes = 2;
		return;
	}
	if(ucs4 < 0x010000){
		out_char->fChar[0] = slim_i18n_ucs_ucs4_n_to_utf8_0(ucs4, 2, 0x0F, 0xE0);
		out_char->fChar[1] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 1);
		out_char->fChar[2] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 0);
		out_char->fSubType = 3;
		if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM){
			out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM;
			out_char->fBytes = 3;
		}else{
			out_char->fBytes = 3;
		}
		return;
	}
	if(ucs4 < 0x0200000){
		out_char->fChar[0] = slim_i18n_ucs_ucs4_n_to_utf8_0(ucs4, 3, 0x07, 0xF0);
		out_char->fChar[1] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 2);
		out_char->fChar[2] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 1);
		out_char->fChar[3] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 0);
		out_char->fSubType = 4;
		out_char->fBytes = 4;
		return;
	}
	if(ucs4 < 0x04000000){
		out_char->fChar[0] = slim_i18n_ucs_ucs4_n_to_utf8_0(ucs4, 4, 0x03, 0xF8);
		out_char->fChar[1] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 3);
		out_char->fChar[2] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 2);
		out_char->fChar[3] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 1);
		out_char->fChar[4] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 0);
		out_char->fSubType = 5;
		out_char->fBytes = 5;
		return;
	}
	if(ucs4 < 0x80000000){
		out_char->fChar[0] = slim_i18n_ucs_ucs4_n_to_utf8_0(ucs4, 5, 0x01, 0xFC);
		out_char->fChar[1] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 4);
		out_char->fChar[2] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 3);
		out_char->fChar[3] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 2);
		out_char->fChar[4] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 1);
		out_char->fChar[5] = slim_i18n_ucs_ucs4_n_to_utf8_x(ucs4, 0);
		out_char->fSubType = 6;
		out_char->fBytes = 6;
		return;
	}

	out_char->fBytes = -1;
	return;
}

#define slim_i18n_ucs_utf8_1_to_ucs4(ochr, byte, be) ((ochr)->fChar[(be) ? 3:0] |= (slim_char)((byte) & 0x3F))
#define slim_i18n_ucs_utf8_2_to_ucs4(ochr, byte, be) (((ochr)->fChar[(be) ? 3:0] |= (slim_char)(((byte) << 6) & 0xC0)), ((ochr)->fChar[(be) ? 2:1] |= (slim_char)(((byte) >> 2) & 0x0F)))
#define slim_i18n_ucs_utf8_3_to_ucs4(ochr, byte, be) ((((ochr)->fChar[(be) ? 2:1] |= (slim_char)((byte) << 4) & 0xF0)), ((ochr)->fChar[(be) ? 1:2] |= (slim_char)(((byte) >> 4) & 0x03)))
#define slim_i18n_ucs_utf8_4_to_ucs4(ochr, byte, be) (((ochr)->fChar[(be) ? 1:2] |= (slim_char)(((byte) << 2) & 0xFC)))
#define slim_i18n_ucs_utf8_5_to_ucs4(ochr, byte, be) ((ochr)->fChar[(be) ? 0:3] |= (slim_char)(((byte) & 0x3F)))
#define slim_i18n_ucs_utf8_6_to_ucs4(ochr, byte, be) ((ochr)->fChar[(be) ? 0:3] |= (slim_char)(((byte) << 6) & 0xC0))

void
slim_i18n_convch_ucs_utf8_to_ucs4(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_4BE : SLIM_CHARSET_UCS_4LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_ASCII &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_CTRL &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UTF8)
		return;

	out_char->fChar[0] = out_char->fChar[1] = 0;
	out_char->fChar[2] = out_char->fChar[3] = 0;
	out_char->fBytes = 4;
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4;

	if( in_char->fType == SLIM_I18NCHAR_TYPE_ASCII
	    || in_char->fType == SLIM_I18NCHAR_TYPE_CTRL){
		out_char->fChar[in_bigendian ? 3:0] = (slim_char)(in_char->fChar[0] & 0x7F);
		return;
	}

	switch(in_char->fSubType){
	case 6:
		if(in_char->fBytes < 6){
			out_char->fBytes = 0;
			break;
		}
		slim_i18n_ucs_utf8_6_to_ucs4(out_char, in_char->fChar[0] & 0x01, in_bigendian);
		slim_i18n_ucs_utf8_5_to_ucs4(out_char, in_char->fChar[1] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_4_to_ucs4(out_char, in_char->fChar[2] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_3_to_ucs4(out_char, in_char->fChar[3] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_2_to_ucs4(out_char, in_char->fChar[4] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_1_to_ucs4(out_char, in_char->fChar[5] & 0x3F, in_bigendian);
		break;
	case 5:
		if(in_char->fBytes < 5){
			out_char->fBytes = 0;
			break;
		}
		slim_i18n_ucs_utf8_5_to_ucs4(out_char, in_char->fChar[0] & 0x03, in_bigendian);
		slim_i18n_ucs_utf8_4_to_ucs4(out_char, in_char->fChar[1] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_3_to_ucs4(out_char, in_char->fChar[2] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_2_to_ucs4(out_char, in_char->fChar[3] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_1_to_ucs4(out_char, in_char->fChar[4] & 0x3F, in_bigendian);
		break;
	case 4:
		if(in_char->fBytes < 4){
			out_char->fBytes = 0;
			break;
		}
		slim_i18n_ucs_utf8_4_to_ucs4(out_char, in_char->fChar[0] & 0x07, in_bigendian);
		slim_i18n_ucs_utf8_3_to_ucs4(out_char, in_char->fChar[1] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_2_to_ucs4(out_char, in_char->fChar[2] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_1_to_ucs4(out_char, in_char->fChar[3] & 0x3F, in_bigendian);
		break;
	case 3:
		if(in_char->fBytes < 3){
			if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM){
				out_char->fChar[in_bigendian ? 2:1] = 0xFE;
				out_char->fChar[in_bigendian ? 3:0] = 0xFF;
				out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM;
			}
			out_char->fBytes = 0;
			break;
		}
		slim_i18n_ucs_utf8_3_to_ucs4(out_char, in_char->fChar[0] & 0x0F, in_bigendian);
		slim_i18n_ucs_utf8_2_to_ucs4(out_char, in_char->fChar[1] & 0x3F, in_bigendian);
		slim_i18n_ucs_utf8_1_to_ucs4(out_char, in_char->fChar[2] & 0x3F, in_bigendian);
		break;
	case 2:
		if(in_char->fBytes < 2){
			out_char->fBytes = 0;
			break;
		}
		slim_i18n_ucs_utf8_2_to_ucs4(out_char, in_char->fChar[0] & 0x1F, in_bigendian);
		slim_i18n_ucs_utf8_1_to_ucs4(out_char, in_char->fChar[1] & 0x3F, in_bigendian);
		break;
	default:
		out_char->fBytes = 0;
		break;
	}
	if(slim_i18n_ucs_ucs4_is_pua(out_char))
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA;
}

void
slim_i18n_convch_ucs_utf8_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar ucs4_ch;
	slim_i18n_convch_ucs_utf8_to_ucs4be(in_char, &ucs4_ch);
	slim_i18n_convch_ucs_ucs4_to_ucs2be(&ucs4_ch, out_char);
}

void
slim_i18n_convch_ucs_ucs2_to_utf8(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar ucs4_ch;
	slim_i18n_convch_ucs_ucs2_to_ucs4be(in_char, &ucs4_ch);
	slim_i18n_convch_ucs_ucs4_to_utf8(&ucs4_ch, out_char);
}

void
slim_i18n_convch_ucs_utf16_to_ucs4(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_word work_ucs4;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_4BE : SLIM_CHARSET_UCS_4LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2 &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UTF16_SP)
		return;

	out_char->fChar[in_bigendian ? 0:3] = 0;
	out_char->fChar[in_bigendian ? 1:2] = 0;
	out_char->fChar[in_bigendian ? 2:1] = in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UTF_16BE) ? 0:1];
	out_char->fChar[in_bigendian ? 3:0] = in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UTF_16BE) ? 1:0];
	out_char->fBytes = 4;
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4;
	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM:
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM;
		break;
	case SLIM_I18NCHAR_TYPE_UCS_UTF16_SP:
		if(in_char->fBytes < 4){
			out_char->fBytes = 0;
			break;
		}
		work_ucs4 = 0x10000 + (
			((in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UTF_16BE) ? 0:3] & 0xFC) << 18)
			| (in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UTF_16BE) ? 1:2] << 10)
			| ((in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UTF_16BE) ? 2:1] & 0xFC) << 8)
			| in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UTF_16BE) ? 3:0] );

		out_char->fChar[in_bigendian ? 0:3] = (slim_byte)((work_ucs4 >> 24) & 0x000000FF);
		out_char->fChar[in_bigendian ? 1:2] = (slim_byte)((work_ucs4 >> 16) & 0x000000FF);
		out_char->fChar[in_bigendian ? 2:1] = (slim_byte)((work_ucs4 >> 8) & 0x000000FF);
		out_char->fChar[in_bigendian ? 3:0] = (slim_byte)(work_ucs4 & 0x000000FF);
		break;
	default:
		break;
	}
	if(slim_i18n_ucs_ucs4_is_pua(out_char))
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA;
}

void
slim_i18n_convch_ucs_ucs4_to_utf16(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_word ucs4;
	slim_byte buf[4];

	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UTF_16BE : SLIM_CHARSET_UTF_16LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4 &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA)
		return;

	ucs4 = slim_i18n_ucs_ucs4_to_int(in_char);
	if(ucs4 < 0x00010000){
		if(ucs4 <= 0x0000D7FF || 0x0000E000 <= ucs4){
			buf[in_bigendian ? 0:1] = (slim_char)((ucs4 >> 8) & 0x00FF);
			buf[in_bigendian ? 1:0] = (slim_char)(ucs4 & 0x00FF);
			if(in_bigendian)
				slim_i18n_getch_ucs_utf16be(buf, 2, out_char);
			else
				slim_i18n_getch_ucs_utf16le(buf, 2, out_char);
			return;
		}
	}else if(ucs4 <= 0x0010FFFF){
		ucs4 -= 0x00010000;
		/* surrogate pair */
		buf[in_bigendian ? 0:1] = (slim_char)(0xD8 | ((ucs4 >> 18) & 0x03));
		buf[in_bigendian ? 1:0] = (slim_char)((ucs4 >> 10) & 0xFF);
		buf[in_bigendian ? 2:3] = (slim_char)(0xD8 | ((ucs4 >> 8) & 0x03));
		buf[in_bigendian ? 3:2] = (slim_char)(ucs4 & 0xFF);
		if(in_bigendian)
			slim_i18n_getch_ucs_utf16be(buf, 4, out_char);
		else
			slim_i18n_getch_ucs_utf16le(buf, 4, out_char);
		return;
	}

}

void
slim_i18n_convch_ucs_utf16_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_bool is_be;

	TI18NChar_Init(out_char, SLIM_CHARSET_UCS_2BE);	
	if(in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2 &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA)
		return;

	if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UTF16_SP)
		return;

	is_be = (in_char->fCharSet == SLIM_CHARSET_UTF_16BE);

	out_char->fType = in_char->fType;
	out_char->fBytes = in_char->fBytes;
	out_char->fChar[0] = in_char->fChar[is_be ? 0 : 1];
	out_char->fChar[1] = in_char->fChar[is_be ? 1 : 0];
}

void
slim_i18n_convch_ucs_ucs2_to_utf16be(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar ucs4_ch;
	slim_i18n_convch_ucs_ucs2_to_ucs4be(in_char, &ucs4_ch);
	slim_i18n_convch_ucs_ucs4_to_utf16be(&ucs4_ch, out_char);
}

void
slim_i18n_convch_ucs_ucs2_to_utf16le(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar ucs4_ch;
	slim_i18n_convch_ucs_ucs2_to_ucs4be(in_char, &ucs4_ch);
	slim_i18n_convch_ucs_ucs4_to_utf16le(&ucs4_ch, out_char);
}

void
slim_i18n_convch_ucs_ucs2_to_ucs4(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_4BE : SLIM_CHARSET_UCS_4LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2 &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA)
		return;

	out_char->fChar[in_bigendian ? 0:3] = 0;
	out_char->fChar[in_bigendian ? 1:2] = 0;
	out_char->fChar[in_bigendian ? 2:1] = in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UCS_2BE) ? 0:1];
	out_char->fChar[in_bigendian ? 3:0] = in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UCS_2BE) ? 1:0];
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4;
	out_char->fBytes = 4;
	if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM){
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM;
		out_char->fBytes = 0;
	}
	if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA)
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA;
}			


void
slim_i18n_convch_ucs_ucs4_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4 &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA)
		return;

	if(in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UCS_4BE) ? 0:3]
	   || in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UCS_4BE) ? 1:2])
	   return;

	out_char->fChar[in_bigendian ? 0:1] = in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UCS_4BE) ? 2:1];
	out_char->fChar[in_bigendian ? 1:0] = in_char->fChar[(in_char->fCharSet == SLIM_CHARSET_UCS_4BE) ? 3:0];
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = 2;
	if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM){
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM;
		out_char->fBytes = 0;
	}
	if(in_char->fType == SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA)
		out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA;
	
}

void (slim_i18n_convch_ucs_ucs2_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_ucs2_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_ucs2_to_ucs2le)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_ucs2_to_ucs2le(in_char, out_char);
}

void (slim_i18n_convch_ucs_ucs2_to_ucs4be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_ucs2_to_ucs4be(in_char, out_char);
}

void (slim_i18n_convch_ucs_ucs2_to_ucs4le)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_ucs2_to_ucs4le(in_char, out_char);
}

void (slim_i18n_convch_ucs_ucs4_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_ucs4_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_ucs4_to_ucs2le)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_ucs4_to_ucs2le(in_char, out_char);
}

/* Western Langset */

void
slim_i18n_convch_ucs_iso8859_1_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_ASCII &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_CTRL &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_ISO_GR &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_ISO_CR)
		return;
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (in_char->fChar[0] == 0x00) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = 0;
	out_char->fChar[in_bigendian ? 1:0] = in_char->fChar[0];
}

void
slim_i18n_convch_ucs_iso8859_15_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	if(in_char->fType != SLIM_I18NCHAR_TYPE_ASCII &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_CTRL &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_ISO_GR &&
	   in_char->fType != SLIM_I18NCHAR_TYPE_ISO_CR)
		return;
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = 2;
	switch(in_char->fChar[0]) {
	case 0xA4:
		out_char->fChar[in_bigendian ? 0:1] = 0x20;
		out_char->fChar[in_bigendian ? 1:0] = 0xAC;
		break;
	case 0xA6:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x60;
		break;
	case 0xA8:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x61;
		break;
	case 0xB4:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x7D;
		break;
	case 0xB8:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x7E;
		break;
	case 0xBC:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x52;
		break;
	case 0xBD:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x53;
		break;
	case 0xBE:
		out_char->fChar[in_bigendian ? 0:1] = 0x01;
		out_char->fChar[in_bigendian ? 1:0] = 0x78;
		break;
	default:
		out_char->fChar[in_bigendian ? 0:1] = 0;
		out_char->fChar[in_bigendian ? 1:0] = in_char->fChar[0];
		break;
	}
}

/* WINDOWS-1252 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_WINDOWS1252_x80_x9F[] = {
	0x20AC, 0x0000, 0x201A, 0x0192,
	0x201E, 0x2026, 0x2020, 0x2021,
	0x02C6,	0x2030, 0x0160, 0x2039,
	0x0152, 0x0000, 0x017D, 0x0000,
	0x0000, 0x2018, 0x2019, 0x201C,
	0x201D, 0x2022, 0x2013, 0x2014,
	0x02DC, 0x2122, 0x0161, 0x203A,
	0x0153, 0x0000, 0x017E, 0x0178
};

void
slim_i18n_convch_ucs_windows1252_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	if(in_char->fType == SLIM_I18NCHAR_TYPE_ASCII ||
	   in_char->fType == SLIM_I18NCHAR_TYPE_CTRL ||
	   in_char->fType == SLIM_I18NCHAR_TYPE_ISO_GR){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}

	if(in_char->fType != SLIM_I18NCHAR_TYPE_ISO_CR)
		return;

	unicode = cSlim_WINDOWS1252_x80_x9F[in_char->fChar[0] - 0x80];
	if(unicode == 0){
		out_char->fBytes = 0;
		return;
	}
	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);
	return;
}

void (slim_i18n_convch_ucs_iso8859_1_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_1_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_iso8859_15_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_15_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1252_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1252_to_ucs2be(in_char, out_char);
}

/* Baltic Langset */

#ifdef SLIM_CONFIG_USE_BALTIC

/* ISO8859-4 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_ISO8859_4_xA0_xFF[] = {
	0x00A0, 0x0104, 0x0138, 0x0156,
	0x00A4, 0x0128, 0x013B, 0x00A7,
	0x00A8,	0x0160, 0x0112, 0x0122,
	0x0166, 0x00AD, 0x017D, 0x00AF,
	0x00B0, 0x0105, 0x02DB, 0x0157,
	0x00B4, 0x0129, 0x013C, 0x02C7,
	0x00B8, 0x0161, 0x0113, 0x0123,
	0x0167, 0x014A, 0x017E, 0x014B,
	0x0100, 0x00C1, 0x00C2, 0x00C3,
	0x00C4, 0x00C5, 0x00C6, 0x012E,
	0x010C,	0x00C9, 0x0118, 0x00CB,
	0x0116, 0x00CD, 0x00CE, 0x012A,
	0x0110, 0x0145, 0x014C, 0x0136,
	0x00D4, 0x00D5, 0x00D6, 0x00D7,
	0x00D8, 0x0172, 0x00DA, 0x00DB,
	0x00DC, 0x0168, 0x016A, 0x00DF,
	0x0101, 0x00E1, 0x00E2, 0x00E3,
	0x00E4, 0x00E5, 0x00E6, 0x012F,
	0x010D,	0x00E9, 0x0119, 0x00EB,
	0x0117, 0x00ED, 0x00EE, 0x012B,
	0x0111, 0x0146, 0x014D, 0x0137,
	0x00F4, 0x00F5, 0x00F6, 0x00F7,
	0x00F8, 0x0173, 0x00FA, 0x00FB,
	0x00FC, 0x0169, 0x016B, 0x02D9
};

void
slim_i18n_convch_ucs_iso8859_4_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;	
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x9F < in_char->fChar[0]  && in_char->fChar[0] <= 0xFF){
		unicode = cSlim_ISO8859_4_xA0_xFF[in_char->fChar[0] - 0xA0];
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

/* WINDOWS-1257 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_WINDOWS1257_xA0_xFF[] = {
	0x00A0, 0x0000, 0x00A2, 0x00A3,
	0x00A4, 0x0000, 0x00A6, 0x00A7,
	0x00D8, 0x00A9, 0x0156, 0x00AB,
	0x00AC, 0x00AD, 0x00AE, 0x00C6,
	0x00B0, 0x00B1, 0x00B2, 0x00B3,
	0x00B4, 0x00B5, 0x00B6, 0x00B7,
	0x00F8, 0x00B9, 0x0157, 0x00BB,
	0x00BC, 0x00BD, 0x00BE, 0x00E6,
	0x0104, 0x012E, 0x0100, 0x0106,
	0x00C4, 0x00C5, 0x0118, 0x0112,
	0x010C, 0x00C9, 0x0179, 0x0116,
	0x0122, 0x0136, 0x012A, 0x013B,
	0x0160, 0x0143, 0x0145, 0x00D3,
	0x014C, 0x00D5, 0x00D6, 0x00D7,
	0x0172, 0x0141, 0x015A, 0x016A,
	0x00DC, 0x017B, 0x017D, 0x00DF,
	0x0105, 0x012F, 0x0101, 0x0107,
	0x00E4, 0x00E5, 0x0119, 0x0113,
	0x010D, 0x00E9, 0x017A, 0x0117,
	0x0123, 0x0137, 0x012B, 0x013C,
	0x0161, 0x0144, 0x0146, 0x00F3,
	0x014D, 0x00F5, 0x00F6, 0x00F7,
	0x0173, 0x0142, 0x015B, 0x016B,
	0x00FC, 0x017C, 0x017E, 0x02D9
};

void
slim_i18n_convch_ucs_windows1257_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;	
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x7F < in_char->fChar[0]  && in_char->fChar[0] < 0xA0){
		switch(in_char->fChar[0]){
		case 0x83:
		case 0x88:
		case 0x8A:
		case 0x8C:
		case 0x98:
		case 0x9A:
		case 0x9C:
		case 0x9F:
			break;
		case 0x8D:
			unicode = 0x00A8;
			break;
		case 0x8E:
			unicode = 0x02C7;
			break;
		case 0x8F:
			unicode = 0x00B8;
			break;
		case 0x9D:
			unicode = 0x00AF;
			break;
		case 0x9E:
			unicode = 0x02DB;
			break;
		default:
			unicode = cSlim_WINDOWS1252_x80_x9F[in_char->fChar[0] - 0x80];
			break;
		}
	}
	else if(0x9F < in_char->fChar[0]  && in_char->fChar[0] <= 0xFF){
		unicode = cSlim_WINDOWS1257_xA0_xFF[in_char->fChar[0] - 0xA0];
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_iso8859_4_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_4_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1257_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1257_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_BALTIC */

/* Central European Langset */

#ifdef SLIM_CONFIG_USE_CENTRAL_EUROPEAN

/* ISO8859-2 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_ISO8859_2_xA0_xFF[] = {
	0x00A0, 0x0104, 0x02D8, 0x0141,
	0x00A4, 0x013D, 0x015A, 0x00A7,
	0x00A8, 0x0160, 0x015E, 0x0164,
	0x0179, 0x00AD, 0x017D, 0x017B,
	0x00B0, 0x0105, 0x02DB, 0x0142,
	0x00B4, 0x013E, 0x015B, 0x02C7,
	0x00B8, 0x0161, 0x015F, 0x0165,
	0x017A, 0x02DD, 0x017E, 0x017C,
	0x0154, 0x00C1, 0x00C2, 0x0102,
	0x00C4, 0x0139, 0x0106, 0x00C7,
	0x010C, 0x00C9, 0x0118, 0x00CB,
	0x011A, 0x00CD, 0x00CE, 0x010E,
	0x0110, 0x0143, 0x0147, 0x00D3,
	0x00D4, 0x0150, 0x00D6, 0x00D7,
	0x0158, 0x016E, 0x00DA, 0x0170,
	0x00DC, 0x00DD, 0x0162, 0x00DF,
	0x0155, 0x00E1, 0x00E2, 0x0103,
	0x00E4, 0x013A, 0x0107, 0x00E7,
	0x010D, 0x00E9, 0x0119, 0x00EB,
	0x011B, 0x00ED, 0x00EE, 0x010F,
	0x0111, 0x0144, 0x0148, 0x00F3,
	0x00F4, 0x0151, 0x00F6, 0x00F7,
	0x0159, 0x016F, 0x00FA, 0x0171,
	0x00FC, 0x00FD, 0x0163, 0x02D9
};

void
slim_i18n_convch_ucs_iso8859_2_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x9F < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		unicode = cSlim_ISO8859_2_xA0_xFF[in_char->fChar[0] - 0xA0];		
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

/* WINDOWS-1250 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_WINDOWS1250_x80_xFF[] = {
	/* 0x80 - 0xFF */
	0x20AC, 0x0000, 0x201A, 0x0000,
	0x201E, 0x2026, 0x2020, 0x2021,
	0x0000, 0x2030, 0x0160, 0x2039,
	0x015A, 0x0164, 0x017D, 0x0179,
	0x0000, 0x2018, 0x2019, 0x201C,
	0x201D, 0x2022, 0x2013, 0x2014,
	0x0000, 0x2122, 0x0161, 0x203A,
	0x015B, 0x0165, 0x017E, 0x017A,
	0x00A0, 0x02C7, 0x02D8, 0x0141,
	0x00A4, 0x0104, 0x00A6, 0x00A7,
	0x00A8, 0x00A9, 0x015E, 0x00AB,
	0x00AC, 0x00AD, 0x00AE, 0x017B,
	0x00B0, 0x00B1, 0x02DB, 0x0142,
	0x00B4, 0x00B5, 0x00B6, 0x00B7,
	0x00B8, 0x0105, 0x015F, 0x00BB,
	0x013D, 0x02DD, 0x013E, 0x017C,
	0x0154, 0x00C1, 0x00C2, 0x0102,
	0x00C4, 0x0139, 0x0106, 0x00C7,
	0x010C, 0x00C9, 0x0118, 0x00CB,
	0x011A, 0x00CD, 0x00CE, 0x010E,
	0x0110, 0x0143, 0x0147, 0x00D3,
	0x00D4, 0x0150, 0x00D6, 0x00D7,
	0x0158, 0x016E, 0x00DA, 0x0170,
	0x00DC, 0x00DD, 0x0162, 0x00DF,
	0x0155, 0x00E1, 0x00E2, 0x0103,
	0x00E4, 0x013A, 0x0107, 0x00E7,
	0x010D, 0x00E9, 0x0119, 0x00EB,
	0x011B, 0x00ED, 0x00EE, 0x010F,
	0x0111, 0x0144, 0x0148, 0x00F3,
	0x00F4, 0x0151, 0x00F6, 0x00F7,
	0x0159, 0x016F, 0x00FA, 0x0171,
	0x00FC, 0x00FD, 0x0163, 0x02D9
};

void
slim_i18n_convch_ucs_windows1250_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x80 <= in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		unicode = cSlim_WINDOWS1250_x80_xFF[in_char->fChar[0] - 0x80];		
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_iso8859_2_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_2_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1250_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1250_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_CENTRAL_EUROPEAN */

/* Cyrillic Langset */

#ifdef SLIM_CONFIG_USE_CYRILLIC

void
slim_i18n_convch_ucs_iso8859_5_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;	
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x9F < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		switch(in_char->fChar[0]){
		case 0xA0:
		case 0xAD:
			unicode = in_char->fChar[0];
			break;
		case 0xF0:
			unicode = 0x2116;
			break;
		case 0xFD:
			unicode = 0x00A7;
			break;
		case 0xFE:
			unicode = 0x045E;
			break;
		default:
			unicode = (slim_short)(in_char->fChar[0] + 0x0360);
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

/* WINDOWS-1251 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_WINDOWS1251_x80_xBF[] = {
	0x0402, 0x0403, 0x201A, 0x0453,
	0x201E, 0x2026, 0x2020, 0x2021,
	0x20AC, 0x2030, 0x0409, 0x2039,
	0x040A, 0x040C, 0x040B, 0x040F,
	0x0452, 0x2018, 0x2019, 0x201C,
	0x201D, 0x2022, 0x2013, 0x2014,
	0x0000, 0x2122, 0x0459, 0x203A,
	0x045A, 0x045C, 0x045B, 0x045F,
	0x00A0, 0x040E, 0x045E, 0x0408,
	0x00A4, 0x0490, 0x00A6, 0x00A7,
	0x0401, 0x00A9, 0x0404, 0x00AB,
	0x00AC, 0x00AD, 0x00AE, 0x0407,
	0x00B0, 0x00B1, 0x0406, 0x0456,
	0x0491, 0x00B5, 0x00B6, 0x00B7,
	0x0451, 0x2116, 0x0454, 0x00BB,
	0x0458, 0x0405, 0x0455, 0x0457
};

void
slim_i18n_convch_ucs_windows1251_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;	
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xC0){
		unicode = cSlim_WINDOWS1251_x80_xBF[in_char->fChar[0] - 0x80];

	}
	else if(0xBF < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		unicode = (slim_short)(in_char->fChar[0] + 0x0350);
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

/* KOI8-R to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_KOI8_R_x80_x9F[] = {
	0x2500, 0x2502, 0x250C, 0x2510,
	0x2514, 0x2518, 0x251C, 0x2524,
	0x252C, 0x2534, 0x253C, 0x2580,
	0x2584, 0x2588, 0x258C, 0x2590,
	0x2591, 0x2592, 0x2593, 0x2320,
	0x25A0, 0x2219, 0x221A, 0x2248,
	0x2264, 0x2265, 0x00A0, 0x2321,
	0x00B0, 0x00B2, 0x00B7, 0x00F7
};

SLIM_PRIVATE SLIM_ROM slim_short cSlim_KOI8_R_xC0_xFF[] = {
	0x044E, 0x0430, 0x0431, 0x0446,
	0x0434, 0x0435, 0x0444, 0x0433,
	0x0445, 0x0438, 0x0439, 0x043A,
	0x043B, 0x043C, 0x043D, 0x043E,
	0x043F, 0x044F, 0x0440, 0x0441,
	0x0442, 0x0443, 0x0436, 0x0432,
	0x044C, 0x044B, 0x0437, 0x0448,
	0x044D, 0x0449, 0x0447, 0x044A,
	0x042E, 0x0410, 0x0411, 0x0426,
	0x0414, 0x0415, 0x0424, 0x0413,
	0x0425, 0x0418, 0x0419, 0x041A,
	0x041B, 0x041C, 0x041D, 0x041E,
	0x041F, 0x042F, 0x0420, 0x0421,
	0x0422, 0x0423, 0x0416, 0x0412,
	0x042C, 0x042B, 0x0417, 0x0428,
	0x042D, 0x0429, 0x0427, 0x042A
};

void
slim_i18n_convch_ucs_koi8_r_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;	
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80){
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x7F < in_char->fChar[0]  && in_char->fChar[0] < 0xA0){
			unicode = cSlim_KOI8_R_x80_x9F[in_char->fChar[0] - 0x80];
	}
	else if(0x9F < in_char->fChar[0]  && in_char->fChar[0] < 0xC0){
		switch(in_char->fChar[0]){
		case 0xA0:
			unicode = 0x2550;
			break;
		case 0xA1:
			unicode = 0x2551;
			break;
		case 0xA2:
			unicode = 0x2552;
			break;
		case 0xA3:
			unicode = 0x0451;
			break;
		case 0xB3:
			unicode = 0x0401;
			break;
		case 0xBF:
			unicode = 0x00a9;
			break;
		default:
			if(0xB4 <= in_char->fChar[0]  && in_char->fChar[0] <= 0xBE){
				unicode = (slim_short)(in_char->fChar[0] + 0x24AE);
			}else
				unicode = (slim_short)(in_char->fChar[0] + 0x24AF);
		}
	}
	else if(0xBF < in_char->fChar[0]  && in_char->fChar[0] <= 0xFF){
			unicode = cSlim_KOI8_R_xC0_xFF[in_char->fChar[0] - 0xC0];
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_iso8859_5_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_5_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1251_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1251_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_koi8_r_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_koi8_r_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_CYRILLIC */

/* Greek Langset */

#ifdef SLIM_CONFIG_USE_GREEK

/* ISO8859-7 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_ISO8859_7_xA0_xBF[] = {
	0x00A0, 0x2018, 0x2019, 0x00A3,
	0x20AC, 0x20AF, 0x00A6, 0x00A7,
	0x00A8,	0x00A9, 0x037A, 0x00AB,
	0x00AC, 0x00AD, 0x0000, 0x2015,
	0x00B0, 0x00B1, 0x00B2, 0x00B3,
	0x0384, 0x0385, 0x0386, 0x00B7,
	0x0388, 0x0389, 0x038A, 0x00BB,
	0x038C, 0x00BD, 0x038E, 0x038F
};

void
slim_i18n_convch_ucs_iso8859_7_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	
	if(in_char->fChar[0] < 0x80) {
		/* same as ISO8859-1 */
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}else if(in_char->fChar[0] > 0x7F && in_char->fChar[0] < 0xA0){
		unicode = 0x0000;
	}else if(in_char->fChar[0] > 0x9F && in_char->fChar[0] < 0xC0){
		/* use ISO8859-7 to Unicode table */
		unicode = cSlim_ISO8859_7_xA0_xBF[in_char->fChar[0] - 0xA0];
	}else{
		/* use offset */
		switch(in_char->fChar[0]) {
			/* 2 exceptional chars */
		case 0xD2:
		case 0xFF:
			unicode = 0x0000;
			break;
		default:
			unicode = (slim_short)(in_char->fChar[0] + 0x02D0);
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);
	
	return;
}

void
slim_i18n_convch_ucs_windows1253_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;

	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	if(in_char->fChar[0] & 0x80){
		if(in_char->fChar[0] > 0x7F && in_char->fChar[0] < 0xA0){
			/* use WINDOWS-1252 to Unicode table */
			switch(in_char->fChar[0]){
				/* 9 exceptional chars */
			case 0x88:
			case 0x8A:
			case 0x8C:
			case 0x8E:
			case 0x98:
			case 0x9A:
			case 0x9C:
			case 0x9E:
			case 0x9F:
				unicode = 0x0000;
				break;
			default:
				unicode = cSlim_WINDOWS1252_x80_x9F[in_char->fChar[0] - 0x80];
				break;
			}
		}else if(in_char->fChar[0] > 0x9F && in_char->fChar[0] < 0xC0){
			/* use ISO8859-7 to Unicode table */
			switch(in_char->fChar[0]){
			/* 7 exceptional chars */
			case 0xA1:
				unicode = 0x0385;
				break;
			case 0xA2:
				unicode = 0x0386;
				break;
			case 0xA4:
				unicode = 0x00A4;
				break;
			case 0xA5:
				unicode = 0x00A5;
				break;
			case 0xAA:
				unicode = 0x0000;
				break;
			case 0xAE:
				unicode = 0x00AE;
				break;
			case 0xB5:
				unicode = 0x00B5;
				break;
			case 0xB6:
				unicode = 0x00B6;
				break;
			default:
				unicode = cSlim_ISO8859_7_xA0_xBF[in_char->fChar[0] - 0xA0];
				break;
			}
		}else{
			/* use offset */
			switch(in_char->fChar[0]) {
				/* 2 exceptional chars */
			case 0xD2:
			case 0xFF:
				unicode = 0x0000;
				break;
			default:
				unicode = (slim_short)(in_char->fChar[0] + 0x02D0);
				break;
			}

		}
	}else{
		/* ASCII */
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_iso8859_7_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_7_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1253_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1253_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_GREEK */

/* Nordic Langset */

#ifdef SLIM_CONFIG_USE_NORDIC

/* ISO8859-10 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_ISO8859_10_xA0_xFF[] = {
	0x00A0, 0x0104, 0x0112, 0x0122,
	0x012A, 0x0128, 0x0136, 0x00A7,
	0x013B, 0x0110, 0x0160, 0x0166,
	0x017D, 0x00AD, 0x016A, 0x014A,
	0x00B0, 0x0105, 0x0113, 0x0123,
	0x012B, 0x0129, 0x0137, 0x00B7,
	0x013C, 0x0111, 0x0161, 0x0167,
	0x017E, 0x2015, 0x016B, 0x014B,
	0x0100, 0x00C1, 0x00C2, 0x00C3,
	0x00C4, 0x00C5, 0x00C6, 0x012E,
	0x010C, 0x00C9, 0x0118, 0x00CB,
	0x0116, 0x00CD, 0x00CE, 0x00CF,
	0x00D0, 0x0145, 0x014C, 0x00D3,
	0x00D4, 0x00D5, 0x00D6, 0x0168,
	0x00D8, 0x0172, 0x00DA, 0x00DB,
	0x00DC, 0x00DD, 0x00DE, 0x00DF,
	0x0101, 0x00E1, 0x00E2, 0x00E3,
	0x00E4, 0x00E5, 0x00E6, 0x012F,
	0x010D, 0x00E9, 0x0119, 0x00EB,
	0x0117, 0x00ED, 0x00EE, 0x00EF,
	0x00F0, 0x0146, 0x014D, 0x00F3,
	0x00F4, 0x00F5, 0x00F6, 0x0169,
	0x00F8, 0x0173, 0x00FA, 0x00FB,
	0x00FC, 0x00FD, 0x00FE, 0x0138
};

void
slim_i18n_convch_ucs_iso8859_10_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}else if(0x9F < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		unicode = cSlim_ISO8859_10_xA0_xFF[in_char->fChar[0] - 0xA0];
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */
	
	return;
}

void (slim_i18n_convch_ucs_iso8859_10_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_10_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_NORDIC */

/* South European Langset */

#ifdef SLIM_CONFIG_USE_SOUTH_EUROPEAN

/* ISO8859-3 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_ISO8859_3_xA0_xFF[] = {
	0x00A0, 0x0126, 0x02D8, 0x00A3,
	0x00A4, 0x0000, 0x0124, 0x00A7,
	0x00A8, 0x0130, 0x015E, 0x011E,
	0x0134, 0x00AD, 0x0000, 0x017B,
	0x00B0, 0x0127, 0x00B2, 0x00B3,
	0x00B4, 0x00B5, 0x0125, 0x00B7,
	0x00B8, 0x0131, 0x015F, 0x011F,
	0x0135, 0x00BD, 0x0000, 0x017C,
	0x00C0, 0x00C1, 0x00C2, 0x0000,
	0x00C4, 0x010A, 0x0108, 0x00C7, 
	0x00C8,	0x00C9, 0x00CA, 0x00CB, 
	0x00CC,	0x00CD, 0x00CE, 0x00CF,
	0x0000, 0x00D1,	0x00D2, 0x00D3, 
	0x00D4,	0x0120,	0x00D6, 0x00D7, 
	0x011C,	0x00D9,	0x00DA, 0x00DB, 
	0x00DC,	0x016C,	0x015C, 0x00DF,
	0x00E0, 0x00E1,	0x00E2, 0x0000,
	0x00E4, 0x010B, 0x0109,	0x00E7,
	0x00E8, 0x00E9, 0x00EA,	0x00EB,
	0x00EC, 0x00ED, 0x00EE,	0x00EF,
	0x0000, 0x00F1, 0x00F2, 0x00F3, 
	0x00F4, 0x0121, 0x00F6, 0x00F7, 
	0x011D, 0x00F9, 0x00FA, 0x00FB, 
	0x00FC, 0x016D, 0x015D, 0x02D9 
};

void
slim_i18n_convch_ucs_iso8859_3_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}else if(0x9F < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		unicode = cSlim_ISO8859_3_xA0_xFF[in_char->fChar[0] - 0xA0];
	}else
		unicode = 0x0000;

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */
	
	return;
}

void (slim_i18n_convch_ucs_iso8859_3_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_3_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_SOUTH_EUROPEAN */

/* Thai Langset */

#ifdef SLIM_CONFIG_USE_THAI

void
slim_i18n_convch_ucs_windows874_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	
	if (in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	} else if (0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0) {
		switch(in_char->fChar[0]) {
		case 0x80:
			unicode = 0x20AC;
			break;
		case 0x85:
			unicode = 0x2026;
			break;
		case 0x91:
			unicode = 0x2018;
			break;
		case 0x92:
			unicode = 0x2019;
			break;
		case 0x93:
			unicode = 0x201C;
			break;
		case 0x94:
			unicode = 0x201D;
			break;
		case 0x95:
			unicode = 0x2022;
			break;
		case 0x96:
			unicode = 0x2013;
			break;
		case 0x97:
			unicode = 0x2014;
			break;
		default:
			unicode = 0x0000;
			break;
		}
	} else {
		switch(in_char->fChar[0]) {
		case 0xA0:
			unicode = 0x00A0;
			break;
		case 0xDB:
		case 0xDC:
		case 0xDD:
		case 0xDE:
		case 0xFC:
		case 0xFD:
		case 0xFE:
		case 0xFF:
			unicode = 0x0000;
			break;
		default:
			unicode = (slim_short)(in_char->fChar[0] + 0x0D60);
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_windows874_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows874_to_ucs2be(in_char, out_char);
}

#endif	/*  SLIM_CONFIG_USE_THAI */

/* Turkish Langset */

#ifdef SLIM_CONFIG_USE_TURKISH

void
slim_i18n_convch_ucs_iso8859_9_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_i18n_convch_ucs_windows1254_to_ucs2(in_char, out_char, in_bigendian);	
}

void
slim_i18n_convch_ucs_windows1254_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;

	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	if(in_char->fChar[0] < 0x80 || 0x9F < in_char->fChar[0]){
		switch(in_char->fChar[0]){
			/* 6 exceptional chars */
		case 0xD0:
			unicode = 0x011E;
			break;
		case 0xF0:
			unicode = 0x011F;
			break;
		case 0xDD:
			unicode = 0x0130;
			break;
		case 0xDE:
			unicode = 0x015E;
			break;
		case 0xFD:
			unicode = 0x0131;
			break;
		case 0xFE:
			unicode = 0x015F;
			break;
		default:
			slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
			return;
		}
	} else {
		/* 0x7F <in_char->fChar[0] < 0xA0 */
		switch(in_char->fChar[0]){
			/* 2 exceptional chars */
		case 0x8E:
		case 0x9E:
			unicode = 0x0000;
			break;
		default:
			unicode = cSlim_WINDOWS1252_x80_x9F[in_char->fChar[0] - 0x80];
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_iso8859_9_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_9_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1254_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1254_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_TURKISH */

/* Arabic Langset */

#ifdef SLIM_CONFIG_USE_ARABIC

void
slim_i18n_convch_ucs_iso8859_6_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x9F < in_char->fChar[0] && in_char->fChar[0] < 0xC0){
		switch(in_char->fChar[0]){
			/*  6 exceptional chars */
		case 0xA0:
			unicode = 0x00A0;
			break;
		case 0xA4:
			unicode = 0x00A4;
			break;
		case 0xAC:
			unicode = 0x060C;
			break;
		case 0xAD:
			unicode = 0x00AD;
			break;
		case 0xBB:
			unicode = 0x061B;
			break;
		case 0xBF:
			unicode = 0x061F;
			break;		
		default:
			break;
		}
	}
	else if(0xBF < in_char->fChar[0] && in_char->fChar[0] < 0xF3){
		switch(in_char->fChar[0]){
			/*  6 exceptional chars */
		case 0xC0:
		case 0xDB:
		case 0xDC:
		case 0xDD:
		case 0xDE:
		case 0xDF:
			break;
		default:
			unicode = (slim_short)(in_char->fChar[0] + 0x0560);
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

/* WINDOWS-1256 to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_WINDOWS1256_0xD7_0xFF[] = {
	0x00D7, 0x0637, 0x0638, 0x0639,
	0x063A, 0x0640, 0x0641, 0x0642,
	0x0643, 0x00E0, 0x0644, 0x00E2,
	0x0645, 0x0646, 0x0647, 0x0648,
	0x00E7, 0x00E8, 0x00E9, 0x00EA,
	0x00EB, 0x0649, 0x064A, 0x00EE,
	0x00EF, 0x064B, 0x064C, 0x064D,
	0x064E, 0x00F4, 0x064F, 0x0650,
	0x00F7, 0x0651, 0x00F9, 0x0652,
	0x00FB, 0x00FC, 0x200E, 0x200F,
	0x06D2
};

void
slim_i18n_convch_ucs_windows1256_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	
	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0){
		switch(in_char->fChar[0]){
			/* 12 exceptional chars */
		case 0x81:
			unicode = 0x067E;
			break;
		case 0x8A:
			unicode = 0x0679;
			break;
		case 0x8D:
			unicode = 0x0686;
			break;
		case 0x8E:
			unicode = 0x0698;
			break;
		case 0x8F:
			unicode = 0x0688;
			break;
		case 0x90:
			unicode = 0x06AF;
			break;
		case 0x98:
			unicode = 0x06A9;
			break;
		case 0x9A:
			unicode = 0x0691;
			break;
		case 0x9C:
			unicode = 0x0153;
			break;
		case 0x9D:
			unicode = 0x200C;
			break;
		case 0x9E:
			unicode = 0x200D;
			break;
		case 0x9F:
			unicode = 0x06BA;
			break;
		default:
			unicode = cSlim_WINDOWS1252_x80_x9F[in_char->fChar[0] - 0x80];
			break;
		}
	}
	else if(0x9F < in_char->fChar[0] && in_char->fChar[0] < 0xC1){
		switch(in_char->fChar[0]){
			/*  5 exceptional chars */
		case 0xA1:
			unicode = 0x060C;
			break;
		case 0xAA:
			unicode = 0x06BE;
			break;
		case 0xBA:
			unicode = 0x061B;
			break;
		case 0xBF:
			unicode = 0x061F;
			break;
		case 0xC0:
			unicode = 0x06C1;
			break;
		default:
			slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
			return;
		}
	}
	else if(0xC0 < in_char->fChar[0] && in_char->fChar[0] < 0xD7){
			unicode = (slim_short)(in_char->fChar[0] + 0x0560);
	}
	else if(0xD6 < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
			unicode = cSlim_WINDOWS1256_0xD7_0xFF[in_char->fChar[0] - 0xD7];
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;

}


void (slim_i18n_convch_ucs_iso8859_6_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_6_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1256_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1256_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_ARABIC */

/* Hebrew Langset */

#ifdef SLIM_CONFIG_USE_HEBREW

void
slim_i18n_convch_ucs_iso8859_8_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x9F < in_char->fChar[0] && in_char->fChar[0] < 0xC0){
		switch(in_char->fChar[0]){
			/*  4 exceptional chars */
		case 0xA1:
		case 0xBF:
			break;
		case 0xAA:
			unicode = 0x00D7;
			break;
		case 0xBA:
			unicode = 0x00F7;
			break;
		default:
			slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
			return;
		}
	}
	else if(0xBF < in_char->fChar[0] && in_char->fChar[0] < 0xE0){
		if(in_char->fChar[0] == 0xDF)
			unicode = 0x2017;
	}
	else if(0xDF < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		switch(in_char->fChar[0]){
			/*  5 exceptional chars */
		case 0xFD:
			unicode = 0x200E;
			break;
		case 0xFE:
			unicode = 0x200F;
			break;
		case 0xFB:
		case 0xFC:
		case 0xFF:
			break;
		default:
			unicode = (slim_short)(in_char->fChar[0] + 0x04F0);
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void
slim_i18n_convch_ucs_windows1255_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	
	unicode = 0x0000;
	if(in_char->fChar[0] < 0x80) {
		slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}
	else if(0x7F < in_char->fChar[0] && in_char->fChar[0] < 0xA0){
		switch(in_char->fChar[0]){
			/* 12 exceptional chars */
		case 0x81:
		case 0x8A:
		case 0x8C:
		case 0x8D:
		case 0x8E:
		case 0x8F:
		case 0x90:
		case 0x9A:
		case 0x9C:
		case 0x9D:
		case 0x9E:
		case 0x9F:
			break;
		default:
			unicode = cSlim_WINDOWS1252_x80_x9F[in_char->fChar[0] - 0x80];
			break;
		}
	}
	else if(0x9F < in_char->fChar[0] && in_char->fChar[0] < 0xC0){
		switch(in_char->fChar[0]){
			/*  3 exceptional chars */
		case 0xA4:
			unicode = 0x20AA;
			break;
		case 0xAA:
			unicode = 0x00D7;
			break;
		case 0xBA:
			unicode = 0x00F7;
			break;
		default:
			slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
			return;
		}
	}
	else if(0xBF < in_char->fChar[0] && in_char->fChar[0] < 0xD4){
		if(in_char->fChar[0] != 0xCA)
			unicode = (slim_short)(in_char->fChar[0] + 0x04F0);
	}
	else if(0xD3 < in_char->fChar[0] && in_char->fChar[0] < 0xD9){
		unicode = (slim_short)(in_char->fChar[0] + 0x051C);
	}
	else if(0xD8 < in_char->fChar[0] && in_char->fChar[0] < 0xE0){
		unicode = 0x0000;
	}
	else if(0xDF < in_char->fChar[0] && in_char->fChar[0] <= 0xFF){
		switch(in_char->fChar[0]){
			/*  5 exceptional chars */
		case 0xFD:
			unicode = 0x200E;
			break;
		case 0xFE:
			unicode = 0x200F;
			break;
		case 0xFB:
		case 0xFC:
		case 0xFF:
			break;
		default:
			unicode = (slim_short)(in_char->fChar[0] + 0x04F0);
			break;
		}
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_iso8859_8_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_iso8859_8_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1255_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1255_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_HEBREW */

#ifdef SLIM_CONFIG_USE_VIETNAMESE

/* VISCII to Unicode table */
SLIM_PRIVATE SLIM_ROM slim_short cSlim_VISCII_x80_xFF[] = {
	0x1EA0, 0x1EAE, 0x1EB0, 0x1EB6,
	0x1EA4, 0x1EA6, 0x1EA8, 0x1EAC,
	0x1EBC, 0x1EB8, 0x1EBE, 0x1EC0,
	0x1EC2, 0x1EC4, 0x1EC6, 0x1ED0,

	0x1ED2, 0x1ED4, 0x1ED6, 0x1ED8,
	0x1EE2, 0x1EDA, 0x1EDC, 0x1EDE,
	0x1ECA, 0x1ECE, 0x1ECC, 0x1EC8,
	0x1EE6, 0x0168, 0x1EE4, 0x1EF2,

	0x00D5, 0x1EAF, 0x1EB1, 0x1EB7,
	0x1EA5, 0x1EA7, 0x1EA9, 0x1EAD,
	0x1EBD, 0x1EB9, 0x1EBF, 0x1EC1,
	0x1EC3, 0x1EC5, 0x1EC7, 0x1ED1,

	0x1ED3, 0x1ED5, 0x1ED7, 0x1EE0,
	0x01A0, 0x1ED9, 0x1EDD, 0x1EDF,
	0x1ECB, 0x1EF0, 0x1EE8, 0x1EEA,
	0x1EEC, 0x01A1, 0x1EDB, 0x01AF,

	0x00C0, 0x00C1, 0x00C2, 0x00C3,
	0x1EA2, 0x0102, 0x1EB3, 0x1EB5,
	0x00C8, 0x00C9, 0x00CA, 0x1EBA,
	0x00CC, 0x00CD, 0x0128, 0x1EF3,

	0x0110, 0x1EE9, 0x00D2, 0x00D3,
	0x00D4, 0x1EA1, 0x1EF7, 0x1EEB,
	0x1EED, 0x00D9, 0x00DA, 0x1EF9,
	0x1EF5, 0x00DD, 0x1EE1, 0x01B0,

	0x00E0, 0x00E1, 0x00E2, 0x00E3,
	0x1EA3, 0x0103, 0x1EEF, 0x1EAB,
	0x00E8, 0x00E9, 0x00EA, 0x1EBB,
	0x00EC, 0x00ED, 0x0129, 0x1EC9,

	0x0111, 0x1EF1, 0x00F2, 0x00F3,
	0x00F4, 0x00F5, 0x1ECF, 0x1ECD,
	0x1EE5, 0x00F9, 0x00FA, 0x0169,
	0x1EE7, 0x00FD, 0x1EE3, 0x1EEE
};

void
slim_i18n_convch_ucs_viscii_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);

	unicode = 0x0000;
	switch (in_char->fChar[0]) {
	case 0x02:
		unicode = 0x1EB2;
		break;
	case 0x05:
		unicode = 0x1EB4;
		break;
	case 0x06:
		unicode = 0x1EAA;
		break;
	case 0x14:
		unicode = 0x1EF6;
		break;
	case 0x19:
		unicode = 0x1EF8;
		break;
	case 0x1E:
		unicode = 0x1EF4;
		break;
	default:
		if (in_char->fChar[0] < 0x80) {
			slim_i18n_convch_ucs_iso8859_1_to_ucs2(in_char, out_char, in_bigendian);
			return;
		} else {
			unicode = cSlim_VISCII_x80_xFF[in_char->fChar[0] - 0x80];
		}
		break;
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */
}

void
slim_i18n_convch_ucs_windows1258_to_ucs2(TI18NChar *in_char, TI18NChar *out_char, slim_bool in_bigendian)
{
	slim_short unicode;
	TI18NChar_Init(out_char, in_bigendian ? SLIM_CHARSET_UCS_2BE : SLIM_CHARSET_UCS_2LE);
	
	unicode = 0x0000;
	switch(in_char->fChar[0]){
		/* 18 exceptional chars */
	case 0x8A:
	case 0x8E:
	case 0x9A:
	case 0x9E:
		break;
	case 0xC3:
		unicode = 0x0102;
		break;
	case 0xCC:
		unicode = 0x0300;
		break;
	case 0xD0:
		unicode = 0x0110;
		break;
	case 0xD2:
		unicode = 0x0309;
		break;
	case 0xD5:
		unicode = 0x01A0;
		break;
	case 0xDD:
		unicode = 0x01AF;
		break;
	case 0xDE:
		unicode = 0x0303;
		break;
	case 0xE3:
		unicode = 0x0103;
		break;
	case 0xEC:
		unicode = 0x0301;
		break;
	case 0xF0:
		unicode = 0x0111;
		break;
	case 0xF2:
		unicode = 0x0323;
		break;
	case 0xF5:
		unicode = 0x01A1;
		break;
	case 0xFD:
		unicode = 0x01B0;
		break;
	case 0xFE:
		unicode = 0x20AB;
		break;
	default:
		slim_i18n_convch_ucs_windows1252_to_ucs2(in_char, out_char, in_bigendian);
		return;
	}

	out_char->fType = SLIM_I18NCHAR_TYPE_UCS_UCS2;
	out_char->fBytes = (unicode == 0x0000) ? -1 : 2;
	out_char->fChar[in_bigendian ? 0:1] = (slim_byte)((unicode & 0xFF00) >> 8);	/* 1st byte */
	out_char->fChar[in_bigendian ? 1:0] = (slim_byte)(unicode & 0x00FF);		/* 2nd byte */

	return;
}

void (slim_i18n_convch_ucs_viscii_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_viscii_to_ucs2be(in_char, out_char);
}

void (slim_i18n_convch_ucs_windows1258_to_ucs2be)(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_i18n_convch_ucs_windows1258_to_ucs2be(in_char, out_char);
}

#endif /* SLIM_CONFIG_USE_VIETNAMESE */

/*
 * checkch
 */

#define slim_i18n_is_utf8_2_1st(c) (((c) & 0xE0) == 0xC0)
#define slim_i18n_is_utf8_2nd(c) (((c) & 0xC0) == 0x80)
#define slim_i18n_is_utf8_3_1st(c) (((c) & 0xF0) == 0xE0)
#define slim_i18n_is_utf8_3rd(c) slim_i18n_is_utf8_2nd((c))
#define slim_i18n_is_utf8_4_1st(c) (((c) & 0xF8) == 0xF0)
#define slim_i18n_is_utf8_4th(c) slim_i18n_is_utf8_2nd((c))
#define slim_i18n_is_utf8_5_1st(c) (((c) & 0xFC) == 0xF8)
#define slim_i18n_is_utf8_5th(c) slim_i18n_is_utf8_2nd((c))
#define slim_i18n_is_utf8_6_1st(c) (((c) & 0xFE) == 0xFC)
#define slim_i18n_is_utf8_6th(c) slim_i18n_is_utf8_2nd((c))

static void
slim_i18n_checkch_ucs_utf8_morethan4(slim_byte *in_s, slim_int in_len, slim_int *out_type, slim_int *out_bytes)
{
	slim_int i, num;
		
	if(slim_i18n_is_utf8_4_1st(in_s[0])){
		num = 4;
	}else if(slim_i18n_is_utf8_5_1st(in_s[0])){
		num = 5;
	}else if(slim_i18n_is_utf8_6_1st(in_s[0])){
		num = 6;
	}else{
		*out_bytes = -1;
		return;
	}

	for(i=1; i < num; i++){
		if(in_len < (i+1)){
			*out_bytes = 0;
			return;
		}
		if(!slim_i18n_is_utf8_2nd(in_s[i])){
			*out_bytes = -i;
			return;
		}
	}
	
	switch(num){
	case 4:
		if(in_s[0] == 0xF0 && in_s[1] < 0x90){
			/* illegal (RFC2279, security considerations) */
			*out_bytes = -4;
			return;
		}
		break;
	case 5:
		if(in_s[0] == 0xF8 && in_s[1] < 0x88){
			/* illegal (RFC2279, security considerations) */
			*out_bytes = -5;
			return;
		}
		break;
	case 6:
		if(in_s[0] == 0xFC && in_s[1] < 0x84){
			/* illegal (RFC2279, security considerations) */
			*out_bytes = -6;
			return;
		}
		break;
	}
	
	*out_bytes = num;
	*out_type = SLIM_I18NCHAR_TYPE_UCS_UTF8;
}

#define SLIM_I18N_CHECKCH_ucs_utf8(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_utf8_2_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_utf8_2nd((s)[1])){\
			if((s)[0] < 0xC2){\
				/* illegal (RFC2279, security considerations) */\
				*(ob) = -2;\
			}else{\
				*(ob) = 2;\
				*(ot) = SLIM_I18NCHAR_TYPE_UCS_UTF8;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}else if(slim_i18n_is_utf8_3_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_utf8_2nd((s)[1])){\
			if((l) < 3){\
				*(ob) = 0;\
			}else if(slim_i18n_is_utf8_3rd((s)[2])){\
				if((s)[0] == 0xE0 && (s)[1] < 0xA0){\
					/* illegal (RFC2279, security considerations) */\
					*(ob) = -3;\
				}else if((s)[0] == 0xEF && (s)[1] == 0xBB && (s)[2] == 0xBF){\
					/* BOM */\
					*(ob) = -3;\
					*(ot) = SLIM_I18NCHAR_TYPE_UCS_UTF8_BOM;\
				}else{\
					*(ob) = 3;\
					*(ot) = SLIM_I18NCHAR_TYPE_UCS_UTF8;\
				}\
			}else{\
				*(ob) = -2;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}else if(slim_i18n_is_utf8_4_1st((s)[0]) || slim_i18n_is_utf8_5_1st((s)[0]) || slim_i18n_is_utf8_6_1st((s)[0])){\
		slim_i18n_checkch_ucs_utf8_morethan4((s),(l),(ot),(ob));\
	}else{\
		*(ob) = -1;\
	}\
}

slim_int slim_i18n_checkch_ucs_utf8(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_utf8(in_str, in_len, out_type, &num);
	return num;
}

#define slim_i18n_is_utf16_high_surrogate_1st(c) (((c) & 0xFC) == 0xD8)
#define slim_i18n_is_utf16_low_surrogate_1st(c) (((c) & 0xFC) == 0xDC)
#define slim_i18n_is_ucs2_bom(c1,c2) ((c1) == 0xFE && (c2) == 0xFF)
#define slim_i18n_is_ucs2_pua(c1,c2) (0xE0 <= (c1) && (c1) <= 0xE8)

#define SLIM_I18N_CHECKCH_ucs_utf16(s,l,ot,ob,be) \
{\
	if((l) < 2){\
		*(ob) = 0;\
	}else if(slim_i18n_is_utf16_high_surrogate_1st((s)[(be) ? 0:1])){\
		if((l) < 4){\
			*(ob) = 0;\
		}else if(slim_i18n_is_utf16_low_surrogate_1st((s)[(be) ? 2:3])){\
			*(ob) = 4;\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UTF16_SP;\
		}else{\
			*(ob) = -2;\
		}\
	}else{\
		*(ob) = 2;\
		if(slim_i18n_is_ucs2_bom((s)[(be) ? 0:1], (s)[(be) ? 1:0])){\
			*(ob) = -2;\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM;\
		}else if(slim_i18n_is_ucs2_pua((s)[(be) ? 0:1], (s)[(be) ? 1:0])){\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA;\
		}else{\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS2;\
		}\
	}\
}

#define SLIM_I18N_CHECKCH_ucs_utf16be(s,l,ot,ob) SLIM_I18N_CHECKCH_ucs_utf16((s),(l),(ot),(ob),slim_true)
#define SLIM_I18N_CHECKCH_ucs_utf16le(s,l,ot,ob) SLIM_I18N_CHECKCH_ucs_utf16((s),(l),(ot),(ob),slim_false)

slim_int slim_i18n_checkch_ucs_utf16be(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_utf16be(in_str, in_len, out_type, &num);
	return num;
}

slim_int slim_i18n_checkch_ucs_utf16le(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_utf16le(in_str, in_len, out_type, &num);
	return num;
}

#define slim_i18n_is_ucs4_bom(c1,c2,c3,c4) ((c1) == 0 && (c2) == 0 && (c3) == 0xFE && (c4) == 0xFF)
#define slim_i18n_is_ucs4_pua(c1,c2,c3,c4) ((c1) == 0 && (c2) == 0 && 0xE0 <= (c3) && (c3) <= 0xE8)

#define SLIM_I18N_CHECKCH_ucs_ucs4(s,l,ot,ob,be) \
{\
	if((l) < 4){\
		*(ob) = 0;\
	}else{\
		*(ob) = 4;\
		if(slim_i18n_is_ucs4_bom((s)[(be)?0:3], (s)[(be)?1:2], (s)[(be)?2:1], (s)[(be)?3:0])){\
			*(ob) = -4;\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS4_BOM;\
		}else if(slim_i18n_is_ucs4_pua((s)[(be)?0:3], (s)[(be)?1:2], (s)[(be)?2:1], (s)[(be)?3:0])){\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS4_PUA;\
		}else{\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS4;\
		}\
	}\
}

#define SLIM_I18N_CHECKCH_ucs_ucs4be(s,l,ot,ob) SLIM_I18N_CHECKCH_ucs_ucs4((s),(l),(ot),(ob),slim_true)
#define SLIM_I18N_CHECKCH_ucs_ucs4le(s,l,ot,ob) SLIM_I18N_CHECKCH_ucs_ucs4((s),(l),(ot),(ob),slim_false)

slim_int slim_i18n_checkch_ucs_ucs4be(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_ucs4be(in_str, in_len, out_type, &num);
	return num;
}

slim_int slim_i18n_checkch_ucs_ucs4le(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_ucs4le(in_str, in_len, out_type, &num);
	return num;
}

#define SLIM_I18N_CHECKCH_ucs_ucs2(s,l,ot,ob,be) \
{\
	if((l) < 2){\
		*(ob) = 0;\
	}else{\
		*(ob) = 2;\
		if(slim_i18n_is_ucs2_bom((s)[(be)?0:1], (s)[(be)?1:0])){\
			*(ob) = -2;\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS2_BOM;\
		}else if(slim_i18n_is_ucs2_pua((s)[(be)?0:1], (s)[(be)?1:0])){\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS2_PUA;\
		}else{\
			*(ot) = SLIM_I18NCHAR_TYPE_UCS_UCS2;\
		}\
	}\
}

#define SLIM_I18N_CHECKCH_ucs_ucs2be(s,l,ot,ob) SLIM_I18N_CHECKCH_ucs_ucs2((s),(l),(ot),(ob),slim_true)
#define SLIM_I18N_CHECKCH_ucs_ucs2le(s,l,ot,ob) SLIM_I18N_CHECKCH_ucs_ucs2((s),(l),(ot),(ob),slim_false)

slim_int slim_i18n_checkch_ucs_ucs2be(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_ucs2be(in_str, in_len, out_type, &num);
	return num;
}

slim_int slim_i18n_checkch_ucs_ucs2le(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ucs_ucs2le(in_str, in_len, out_type, &num);
	return num;
}

/*
 * getch
 */

void
slim_i18n_getch_ucs_utf8(slim_byte *in_s, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_s, in_len, out_char, SLIM_CHARSET_UTF_8, SLIM_I18N_CHECKCH_ucs_utf8,num);
	if(in_s[0] >= 0x80){
		if(slim_i18n_is_utf8_2_1st(in_s[0])){
			out_char->fSubType = 2;
		}else if(slim_i18n_is_utf8_3_1st(in_s[0])){
			out_char->fSubType = 3;
		}else if(slim_i18n_is_utf8_4_1st(in_s[0])){
			out_char->fSubType = 4;
		}else if(slim_i18n_is_utf8_5_1st(in_s[0])){
			out_char->fSubType = 5;
		}else if(slim_i18n_is_utf8_6_1st(in_s[0])){
			out_char->fSubType = 6;
		}
	}
}

void
slim_i18n_getch_ucs_ucs2be(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UCS_2BE, SLIM_I18N_CHECKCH_ucs_ucs2be,num);
}

void
slim_i18n_getch_ucs_ucs2le(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UCS_2LE, SLIM_I18N_CHECKCH_ucs_ucs2le,num);
}

void
slim_i18n_getch_ucs_utf16be(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UTF_16BE, SLIM_I18N_CHECKCH_ucs_utf16be,num);
}

void
slim_i18n_getch_ucs_utf16le(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UTF_16LE, SLIM_I18N_CHECKCH_ucs_utf16le,num);
}

void
slim_i18n_getch_ucs_ucs4be(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UCS_4BE, SLIM_I18N_CHECKCH_ucs_ucs4be,num);
}

void
slim_i18n_getch_ucs_ucs4le(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UCS_4BE, SLIM_I18N_CHECKCH_ucs_ucs4le,num);
}
