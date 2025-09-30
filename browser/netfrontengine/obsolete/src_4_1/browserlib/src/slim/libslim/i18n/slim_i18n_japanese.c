/*
	slim_i18n_japanese.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_JAPANESE

#define SLIM_KANJI_BLOCKSIZE	16

/* API */

static slim_bool
GuessJapanese_IsSymbol(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] == 0xA1
			&& 0xA1 <= in_char->fChar[1] && in_char->fChar[1] <= 0xFE)
			|| (in_char->fChar[0] == 0xA2
			&& 0xA1 <= in_char->fChar[1] && in_char->fChar[1] <= 0xAE);
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] == 0x21
			&& 0x21 <= in_char->fChar[1] && in_char->fChar[1] <= 0x7E)
			|| (in_char->fChar[0] == 0x22
			&& 0x21 <= in_char->fChar[1] && in_char->fChar[1] <= 0x2E);
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] == 0x81
			&& 0x40 <= in_char->fChar[1] && in_char->fChar[1] <= 0xAC && in_char->fChar[1] != 0x7F);
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsNumber(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] == 0xA3
			&& 0xB0 <= in_char->fChar[1] && in_char->fChar[1] <= 0xB9);
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] == 0x23
			&& 0x30 <= in_char->fChar[1] && in_char->fChar[1] <= 0x39);
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] == 0x82
			&& 0x4F <= in_char->fChar[1] && in_char->fChar[1] <= 0x58);
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsAlphabet(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] == 0xA3
			&& ((0xC1 <= in_char->fChar[1] && in_char->fChar[1] <= 0xDA) ||
			(0xE1 <= in_char->fChar[1] && in_char->fChar[1] <= 0xFA)) );
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] == 0x23
			&& ((0x41 <= in_char->fChar[1] && in_char->fChar[1] <= 0x5A) ||
			(0x61 <= in_char->fChar[1] && in_char->fChar[1] <= 0x7A)) );
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] == 0x82
			&& ((0x60 <= in_char->fChar[1] && in_char->fChar[1] <= 0x79) ||
			(0x81 <= in_char->fChar[1] && in_char->fChar[1] <= 0x9A)) );
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsHiragana(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] == 0xA4
			&& 0xA0 < in_char->fChar[1] && in_char->fChar[1] < 0xF4);
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] == 0x24
			&& 0x20 < in_char->fChar[1] && in_char->fChar[1] < 0x74);
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] == 0x82
			&& 0x9F < in_char->fChar[1] && in_char->fChar[1] < 0xF1);
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsKatakana(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] == 0xA5
			&& 0xA0 < in_char->fChar[1] && in_char->fChar[1] < 0xF7);
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] == 0x25
			&& 0x20 < in_char->fChar[1] && in_char->fChar[1] < 0x77);
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] == 0x83
			&& 0x3F < in_char->fChar[1] && in_char->fChar[1] < 0x97
			&& in_char->fChar[1] != 0x7F);
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsPunctuation(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] == 0xA1
			&& (0xA2 == in_char->fChar[1] || in_char->fChar[1] == 0xA3));
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] == 0x21
			&& (0x22 == in_char->fChar[1] || in_char->fChar[1] == 0x23));
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] == 0x81
			&& (0x41 == in_char->fChar[1] || in_char->fChar[1] == 0x42));
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsKanji1(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] >= 0xB0 && in_char->fChar[0] <= 0xCE) || (in_char->fChar[0] == 0xCF && in_char->fChar[1] <= 0xD3);
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] >= 0x30 && in_char->fChar[0] <= 0x4E) || (in_char->fChar[0] == 0x4F && in_char->fChar[1] <= 0x53);
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] >= 0x88 && in_char->fChar[0] < 0x97) || (in_char->fChar[0] == 0x98 && in_char->fChar[1] <= 0x72);
	default:
		return slim_false;
	}
}

static slim_bool
GuessJapanese_IsKanji2(TI18NChar *in_char)
{
	if(in_char->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_false;
	switch(in_char->fCharSet){
	case SLIM_CHARSET_EUC_JP:
		return (in_char->fChar[0] >= 0xD0 && in_char->fChar[0] <= 0xF3) || (in_char->fChar[0] == 0xF4 && in_char->fChar[1] <= 0xA6);
	case SLIM_CHARSET_ISO_2022_JP:
		return (in_char->fChar[0] >= 0x50 && in_char->fChar[0] <= 0x73) || (in_char->fChar[0] == 0x74 && in_char->fChar[1] <= 0x26);
	case SLIM_CHARSET_SHIFT_JIS:
		return (in_char->fChar[0] >= 0x98 && in_char->fChar[0] <= 0xE9) || (in_char->fChar[0] == 0xEA && in_char->fChar[1] <= 0xA4);
	default:
		return slim_false;
	}
}

enum {
	SLIM_GUESSJAPANESE_SCORE_KATAKANA = 3,
	SLIM_GUESSJAPANESE_SCORE_HIRAGANA = 3,
	SLIM_GUESSJAPANESE_SCORE_SYMBOL = 1,
	SLIM_GUESSJAPANESE_SCORE_NUMBER = 1,
	SLIM_GUESSJAPANESE_SCORE_ALPHABET = 1,
	SLIM_GUESSJAPANESE_SCORE_PUNCT = 3,
	SLIM_GUESSJAPANESE_SCORE_KANJI1 = 2,
	SLIM_GUESSJAPANESE_SCORE_KANJI2 = 1,
	SLIM_GUESSJAPANESE_SCORE_ESC = 10
};

static slim_bool
GuessJapanese_IsAmbuiguous(TI18NChar *in_ch)
{
	slim_int c0, c1;
	if(in_ch->fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return slim_true;
	c0 = in_ch->fChar[0];
	c1 = in_ch->fChar[1];
	switch(in_ch->fCharSet){
	case SLIM_CHARSET_ISO_2022_JP:
		return slim_false;
	case SLIM_CHARSET_EUC_JP:
		return ((0xA1 <= c0 && c0 <= 0xDF) && (0xA1 <= c1 && c1 <= 0xDF)) || 0xE0 <= c0;
	case SLIM_CHARSET_SHIFT_JIS:
		return (c0 == 0x8E && 0xA1 <= c1 && c1 <= 0xDF) || 0xE0 <= c0;
	default:
		return slim_true;
	}
}

static void
GuessJapanese_Read(slim_split_ss *inout_ss, TI18NGuessCtx *in_ctx)
{
	TI18NChar one_ch;
	slim_int read_len;
	TISO2022Ctx iso2022ctx;
	slim_bool is_ambiguous;

	TISO2022Ctx_JIS_Init(&iso2022ctx);

	while(inout_ss->len > 0){
		if(in_ctx->fCharSet == SLIM_CHARSET_ISO_2022_JP)
			slim_i18n_getch_ja_jis7(inout_ss->s, inout_ss->len, &one_ch, &iso2022ctx);
		else
			TI18NChar_FastReadString(&one_ch, inout_ss->s, inout_ss->len, in_ctx->fCharSet, &read_len);
		read_len = SLIM_ABS(one_ch.fBytes);
		if(read_len == 0)
			break;
		SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, read_len);
		if(one_ch.fBytes < 0)
			in_ctx->fInvalidBytes += read_len;
		else if(one_ch.fType != SLIM_I18NCHAR_TYPE_ASCII && one_ch.fType != SLIM_I18NCHAR_TYPE_CTRL){
			is_ambiguous = GuessJapanese_IsAmbuiguous(&one_ch);
			if(GuessJapanese_IsHiragana(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_HIRAGANA;
			else if(GuessJapanese_IsPunctuation(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_PUNCT;
			else if(GuessJapanese_IsKatakana(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_KATAKANA;
			else if(GuessJapanese_IsKanji1(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_KANJI1;
			else if(GuessJapanese_IsSymbol(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_SYMBOL;
			else if(GuessJapanese_IsNumber(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_NUMBER;
			else if(GuessJapanese_IsAlphabet(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_ALPHABET;
			else if(GuessJapanese_IsKanji2(&one_ch))
				in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_KANJI2;

			if(one_ch.fCharSet == SLIM_CHARSET_ISO_2022_JP
			   && one_ch.fType == SLIM_I18NCHAR_TYPE_ISO_ESC_G0){
				switch(iso2022ctx.fGL){
				case SLIM_ISO2022_CHSET_JISX0201_KANA:
				case SLIM_ISO2022_CHSET_JISX0208_1978:
				case SLIM_ISO2022_CHSET_JISX0208_1983:
				case SLIM_ISO2022_CHSET_JISX0201_LATIN:
				case SLIM_ISO2022_CHSET_ISO_646:
					in_ctx->fCharTypeScore += SLIM_GUESSJAPANESE_SCORE_ESC;
				}
				is_ambiguous = slim_false;
			}
			if(is_ambiguous)
				in_ctx->fAmbiguousBytes += read_len;
			else
				in_ctx->fValidBytes += read_len;
		}
	}
}

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_CalcReliabilityInvalidBias[] = {
	255, 255, 250, 230, 190, 130, 80, 15, 1, 0
};

static slim_int
CharSet_CalcReliability(TI18NGuessCtx *in_ctx, slim_int in_len)
{
	slim_int valid_len, score, inval_ratio;

	valid_len = in_ctx->fValidBytes + in_ctx->fAmbiguousBytes;
	if(valid_len == 0)
		return 0;
	score = in_ctx->fCharTypeScore * 255 / valid_len;
	inval_ratio = in_ctx->fInvalidBytes * 9 / (valid_len + in_ctx->fInvalidBytes);
	return score * cSlim_CalcReliabilityInvalidBias[inval_ratio] / 255;
}

#define SLIM_GUESSJAPANESE_CHARSETS 3

slim_int
CharSet_GuessJapanese(void *in_p, slim_int in_len, slim_bool in_eod, slim_int *out_score)
{
	slim_int i, cur_score, survivor_score;
	slim_split_ss ss;
	TI18NGuessCtx guess_ctx[SLIM_GUESSJAPANESE_CHARSETS], *survivor;

	TI18NGuessCtx_Init(&guess_ctx[0], SLIM_CHARSET_SHIFT_JIS);
	TI18NGuessCtx_Init(&guess_ctx[1], SLIM_CHARSET_EUC_JP);
	TI18NGuessCtx_Init(&guess_ctx[2], SLIM_CHARSET_ISO_2022_JP);
	
	if(out_score)
		*out_score = 0;
	for(i=0; i<SLIM_GUESSJAPANESE_CHARSETS; i++){
		SLIM_SPLIT_SS_SET(ss, in_p, in_len);
		GuessJapanese_Read(&ss, &guess_ctx[i]);
	}

	survivor = slim_nil;
	survivor_score = 0;
	for(i=0; i<SLIM_GUESSJAPANESE_CHARSETS; i++){
		cur_score = CharSet_CalcReliability(&guess_ctx[i], in_len);
		if(cur_score > survivor_score){
			survivor = &guess_ctx[i];
			survivor_score = cur_score;
		}
	}

	if(!survivor || (survivor_score < 10 && !in_eod)){
		return SLIM_CHARSET_UNCERTAIN;
	}
	if(out_score){
		*out_score = ((survivor->fValidBytes + survivor->fAmbiguousBytes) * 100) / (survivor->fValidBytes + survivor->fInvalidBytes + survivor->fAmbiguousBytes);
	}
	return survivor->fCharSet;
}

/*
 * ISO-2022-JP
 */
static void
slim_i18n_convch_write_space(slim_byte **out_buf, slim_int *out_len, slim_int in_charset)
{
	TI18NChar space;
	slim_int num;

	switch (in_charset) {
	case SLIM_CHARSET_EUC_JP:
		TI18NChar_Init(&space, SLIM_CHARSET_EUC_JP);
		space.fChar[0] = 0xa1;
		space.fChar[1] = 0xa1;
		break;
	case SLIM_CHARSET_SHIFT_JIS:
	default:
		TI18NChar_Init(&space, SLIM_CHARSET_SHIFT_JIS);
		space.fChar[0] = 0x81;
		space.fChar[1] = 0x40;
		break;
	}
	space.fBytes = 2;
	SLIM_I18N_CONVCH_WRITE_CHAR(*out_buf, &space, num);
	*out_len += space.fBytes;
}

static slim_int
TI18NString_Japanese_ConvertFromJIS(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_split_ss ss;
	slim_int read_len;
	TI18NChar jis_ch, to_ch;
	TISO2022Ctx ctx;
	slim_byte *write_ptr = out_buf;
	slim_int write_len = 0, num;
	slim_int last_esc_off_src = 0, last_esc_off_dest = 0;
	slim_int esc_byte = -1;
	slim_bool esc_check = slim_false;
	slim_char esc_seq_bytes = 0x00;
	slim_int esc_loc;

	TISO2022Ctx_JIS_Init(&ctx);

	SLIM_SPLIT_SS_SET(ss, TI18NString_String(self), TI18NString_Bytes(self));

	while(ss.len > 0){
		slim_i18n_getch_ja_jis7(ss.s, ss.len, &jis_ch, &ctx);
		read_len = SLIM_ABS(jis_ch.fBytes);
		if(read_len == 0){
			break;
		}
		if (jis_ch.fType == SLIM_I18NCHAR_TYPE_ISO_ESC_G0) {
			if ((esc_byte == -1) && (ss.s[1] == 0x28) && (ss.s[2] == 'B')) {
				slim_i18n_convch_write_space(&write_ptr, &write_len, in_dest_charset);
			}
			if (esc_check) {
				slim_i18n_convch_write_space(&write_ptr, &write_len, in_dest_charset);
			}
			switch (ss.s[1]) {
			case 0x24:
				if (ss.s[2] == 0x28) {
					esc_loc = 3;
				} else {
					esc_loc = 2;
				}
				if ((esc_byte == 2) && (esc_seq_bytes == ss.s[esc_loc])) {
					slim_i18n_convch_write_space(&write_ptr, &write_len, in_dest_charset);
				}
				esc_byte = 2;
				esc_check = slim_true;
				esc_seq_bytes = ss.s[esc_loc];
				break;
			case 0x28:
			default:
				if ((esc_byte == 1) && (esc_seq_bytes == ss.s[2])) {
					slim_i18n_convch_write_space(&write_ptr, &write_len, in_dest_charset);
				}
				esc_byte = 1;
				esc_check = slim_true;
				esc_seq_bytes = ss.s[2];
				break;
			}

			last_esc_off_src = ss.s - TI18NString_String(self);
			last_esc_off_dest = write_len;
			SLIM_SS_FORWARD(ss.s, ss.len, read_len);
			continue;
		}
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		if(jis_ch.fBytes < 1) {
			slim_i18n_convch_write_space(&write_ptr, &write_len, in_dest_charset);
		}

		switch(in_dest_charset){
		case SLIM_CHARSET_EUC_JP:
			if (esc_byte != -1 && esc_byte != jis_ch.fBytes){
				slim_i18n_convch_write_space(&write_ptr, &write_len, SLIM_CHARSET_EUC_JP);
			}
			slim_i18n_convch_ja_jis7_to_euc(&jis_ch, &to_ch);
			break;
		case SLIM_CHARSET_SHIFT_JIS:
		default:
			if (esc_byte != -1 && esc_byte != jis_ch.fBytes){
				slim_i18n_convch_write_space(&write_ptr, &write_len, SLIM_CHARSET_SHIFT_JIS);
			}
			slim_i18n_convch_ja_jis7_to_sjis(&jis_ch, &to_ch);
			break;
		}

		if(to_ch.fBytes < 1)
			continue;
		esc_check = slim_false;
		SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &to_ch, num);
		write_len += to_ch.fBytes;
	}

	if(ctx.fGL != SLIM_ISO2022_CHSET_ISO_646 
	   && ctx.fGL != SLIM_ISO2022_CHSET_JISX0201_LATIN){
		/* rewind until last escape sequence. */
		ss.s = TI18NString_String(self) + last_esc_off_src;
		if (out_buf != slim_nil) {
			write_len = last_esc_off_dest;
		}
	}

	*out_read_len = (ss.s - TI18NString_String(self));
	return write_len;
}

static slim_int
TI18NString_Japanese_ConvertToJIS(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_split_ss ss;
	slim_int read_len;
	TI18NChar jis_ch, from_ch, esc_ch;
	slim_byte *write_ptr = out_buf;
	slim_int write_len = 0, num;
	slim_int current_GL = SLIM_ISO2022_CHSET_ISO_646;

	esc_ch.fType = SLIM_I18NCHAR_TYPE_ISO_ESC_G0;
	
	SLIM_SPLIT_SS_SET(ss, TI18NString_String(self), TI18NString_Bytes(self));
	while(ss.len > 0){
		TI18NChar_FastReadString(&from_ch, ss.s, ss.len, TI18NString_CharSet(self), &read_len);
		if(read_len == 0) /* too short to get */
			break;
		SLIM_SS_FORWARD(ss.s, ss.len, read_len);
		if(from_ch.fBytes < 0){ /* illegal byte sequence */
			continue;
		}

		switch(TI18NString_CharSet(self)){
		case SLIM_CHARSET_EUC_JP:
			slim_i18n_convch_ja_euc_to_jis7(&from_ch, &jis_ch);
			break;
		case SLIM_CHARSET_SHIFT_JIS:
		default:
			slim_i18n_convch_ja_sjis_to_jis7(&from_ch, &jis_ch);
			break;
		}

		if(jis_ch.fBytes < 1)
			continue;

		/* insert escape sequence */
		switch(jis_ch.fType){
		case SLIM_I18NCHAR_TYPE_JP_C0:
		case SLIM_I18NCHAR_TYPE_JP_LATIN:
			if(current_GL == SLIM_ISO2022_CHSET_ISO_646
			   || current_GL == SLIM_ISO2022_CHSET_JISX0201_LATIN)
				break;
			esc_ch.fSubType = SLIM_ISO2022_CHSET_ISO_646;
			slim_i18n_iso2022_make_esc(&esc_ch);
			if(esc_ch.fBytes < 1)
				continue;
			SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &esc_ch, num);
			write_len += esc_ch.fBytes;
			current_GL = SLIM_ISO2022_CHSET_ISO_646;
			break;
		case SLIM_I18NCHAR_TYPE_JP_KANA:
			if(current_GL == SLIM_ISO2022_CHSET_JISX0201_KANA)
				break;
			esc_ch.fSubType = SLIM_ISO2022_CHSET_JISX0201_KANA;
			slim_i18n_iso2022_make_esc(&esc_ch);
			if(esc_ch.fBytes < 1)
				continue;
			SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &esc_ch, num);
			write_len += esc_ch.fBytes;
			current_GL = SLIM_ISO2022_CHSET_JISX0201_KANA;
			break;
		case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
			if(current_GL == SLIM_ISO2022_CHSET_JISX0208_1978
			   || current_GL == SLIM_ISO2022_CHSET_JISX0208_1983 )
				break;
			esc_ch.fSubType = SLIM_ISO2022_CHSET_JISX0208_1983;
			slim_i18n_iso2022_make_esc(&esc_ch);
			if(esc_ch.fBytes < 1)
				continue;
			SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &esc_ch, num);
			write_len += esc_ch.fBytes;
			current_GL = SLIM_ISO2022_CHSET_JISX0208_1983;
			break;
		default:
			continue;
		}

		SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &jis_ch, num);
		write_len += jis_ch.fBytes;
	}

	if(current_GL != SLIM_ISO2022_CHSET_JISX0201_LATIN 
	   && current_GL != SLIM_ISO2022_CHSET_ISO_646){
		esc_ch.fSubType = SLIM_ISO2022_CHSET_ISO_646;
		slim_i18n_iso2022_make_esc(&esc_ch);
		if(esc_ch.fBytes > 0){
			SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &esc_ch, num);
			write_len += esc_ch.fBytes;
		}
	}
	*out_read_len = ss.s - TI18NString_String(self);
	return write_len;
}


slim_int
TI18NString_Japanese_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	if(TI18NString_CharSet(self) == SLIM_CHARSET_ISO_2022_JP)
		return TI18NString_Japanese_ConvertFromJIS(self, out_read_len, out_buf, in_dest_charset);
	if(in_dest_charset == SLIM_CHARSET_ISO_2022_JP)
		return TI18NString_Japanese_ConvertToJIS(self, out_read_len, out_buf, in_dest_charset);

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
		if(in_dest_charset == SLIM_CHARSET_SHIFT_JIS){
			slim_i18n_convch_ja_euc_to_sjis(&from_ch, &to_ch);
		}else{
			slim_i18n_convch_ja_sjis_to_euc(&from_ch, &to_ch);
		}
		
		if(to_ch.fBytes < 0)
			continue;

		SLIM_I18N_CONVCH_WRITE_CHAR(ptr, &to_ch, num);
		written_len += to_ch.fBytes;
	}

	*out_read_len = TI18NStringIterator_Offset(&itr);
	return written_len;
}

slim_int
CharSet_ConvertJapanese(void* out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_SHIFT_JIS || in_to_charset == SLIM_CHARSET_EUC_JP || in_to_charset == SLIM_CHARSET_ISO_2022_JP);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_SHIFT_JIS || in_from_charset == SLIM_CHARSET_EUC_JP || in_from_charset == SLIM_CHARSET_ISO_2022_JP);
	SLIM_ASSERT(in_from_charset != in_to_charset);

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Japanese_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

/*
 * Zenkaku to Hankaku
 */

SLIM_PRIVATE SLIM_ROM slim_char cSlim_ZenToHan_Kigou[] = {
/* 8140 */	0x20, 0xa4, 0xa1, 0x2c, 0x2e, 0xa5, 0x3a, 0x3b,
		0x3f, 0x21, 0xde, 0xdf, 0, 0, 0, 0x5e,
/* 8150 */	0, 0x5f, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0xb0, 0, 0, 0x2f, 0,
/* 8160 */	0x7e, 0, 0x7c, 0, 0, 0x60, 0x27, 0,
		0x22, 0x28, 0x29, 0, 0, 0x5b, 0x5d, 0x7b,
/* 8170 */	0x7d, 0, 0, 0, 0, 0xa2, 0xa3, 0,
		0, 0, 0, 0x2b, 0x2d, 0, 0, 0,
/* 8180 */	0, 0x3d, 0, 0x3c, 0x3e, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0x5c,
/* 8190 */	0x24, 0, 0, 0x25, 0x23, 0x26, 0x2a, 0x40
};

#define SLIM_ZEN2HAN_DAKUON_MASK 0x0100
#define SLIM_ZEN2HAN_HANDAKUON_MASK 0x0200

SLIM_PRIVATE SLIM_ROM slim_half cSlim_ZenToHan_Kana[] = {
/* 8340 */	0x00a7, 0x00b1, 0x00a8, 0x00b2, 0x00a9, 0x00b3, 0x00aa, 0x00b4,
		0x00ab, 0x00b5, 0x00b6, 0x01b6, 0x00b7, 0x01b7, 0x00b8, 0x01b8,
/* 8350 */	0x00b9, 0x01b9, 0x00ba, 0x01ba, 0x00bb, 0x01bb, 0x00bc, 0x01bc,
		0x00bd, 0x01bd, 0x00be, 0x01be, 0x00bf, 0x01bf, 0x00c0, 0x01c0,
/* 8360 */	0x00c1, 0x01c1, 0x00af, 0x00c2, 0x01c2, 0x00c3, 0x01c3, 0x00c4,
		0x01c4, 0x00c5, 0x00c6, 0x00c7, 0x00c8, 0x00c9, 0x00ca, 0x01ca,
/* 8370 */	0x02ca, 0x00cb, 0x01cb, 0x02cb, 0x00cc, 0x01cc, 0x02cc, 0x00cd,
		0x01cd, 0x02cd,  0x00ce, 0x01ce, 0x02ce, 0x00cf, 0x00d0, 0, 
/* 8380 */	0x00d1, 0x00d2, 0x00d3, 0x00ac, 0x00d4, 0x00ad, 0x00d5, 0x00ae,
		0x00d6, 0x00d7, 0x00d8, 0x00d9, 0x00da, 0x00db, 0, 0x00dc, 
/* 8390 */	0, 0, 0x00a6, 0x00dd, 0x01b3, 0, 0, 0
};

/* input must be a valid shiift-jis encoded character */
void
slim_i18n_convch_ja_sjis_zenkaku_to_hankaku(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_SHIFT_JIS);

	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
	case SLIM_I18NCHAR_TYPE_JP_C0:
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		out_char->fChar[0] = in_char->fChar[0];
		out_char->fBytes = 1;
		out_char->fType = in_char->fType;
		break;
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2)
			break;
		if(in_char->fChar[0] == 0x81 && 0x40 <= in_char->fChar[1] && in_char->fChar[1] <= 0x97){
			if(cSlim_ZenToHan_Kigou[in_char->fChar[1] - 0x40] == 0){
				out_char->fChar[0] = in_char->fChar[0];
				out_char->fChar[1] = in_char->fChar[1];
				out_char->fBytes = 2;
				out_char->fType = in_char->fType;
			}else{
				out_char->fChar[0] = cSlim_ZenToHan_Kigou[in_char->fChar[1] - 0x40];
				out_char->fBytes = 1;
				out_char->fType = cSlim_ZenToHan_Kigou[in_char->fChar[1] - 0x40] < 0x80 ? SLIM_I18NCHAR_TYPE_JP_LATIN : SLIM_I18NCHAR_TYPE_JP_KANA;
			}
		}else if(in_char->fChar[0] == 0x82 && 0x4f <= in_char->fChar[1] && in_char->fChar[1] <= 0x58){
				/* 0-9 */
			out_char->fChar[0] = (slim_char)(0x30 + (in_char->fChar[1] - 0x4f));
			out_char->fBytes = 1;
			out_char->fType = SLIM_I18NCHAR_TYPE_JP_LATIN;
		}else if(in_char->fChar[0] == 0x82 && 0x60 <= in_char->fChar[1] && in_char->fChar[1] <= 0x79){
				/* A-Z */
			out_char->fChar[0] = (slim_char)(0x41 + (in_char->fChar[1] - 0x60));
			out_char->fBytes = 1;
			out_char->fType = SLIM_I18NCHAR_TYPE_JP_LATIN;
		}else if(in_char->fChar[0] == 0x82 && 0x81 <= in_char->fChar[1] && in_char->fChar[1] <= 0x9a){
				/* a-z */
			out_char->fChar[0] = (slim_char)(0x61 + (in_char->fChar[1] - 0x81));
			out_char->fBytes = 1;
			out_char->fType = SLIM_I18NCHAR_TYPE_JP_LATIN;
		}else if(in_char->fChar[0] == 0x83 && 0x40 <= in_char->fChar[1] && in_char->fChar[1] <= 0x97){
			if(cSlim_ZenToHan_Kana[in_char->fChar[1] - 0x40] & SLIM_ZEN2HAN_DAKUON_MASK){
				out_char->fChar[0] = (slim_char)(cSlim_ZenToHan_Kana[in_char->fChar[1] - 0x40] & 0x00ff);
				out_char->fChar[1] = 0xDE;
				out_char->fBytes = 2;
				out_char->fType = SLIM_I18NCHAR_TYPE_JP_KANA;
			}
			else if(cSlim_ZenToHan_Kana[in_char->fChar[1] - 0x40] & SLIM_ZEN2HAN_HANDAKUON_MASK){
				out_char->fChar[0] = (slim_char)(cSlim_ZenToHan_Kana[in_char->fChar[1] - 0x40] & 0x00ff);
				out_char->fChar[1] = 0xDF;
				out_char->fBytes = 2;
				out_char->fType = SLIM_I18NCHAR_TYPE_JP_KANA;
			}
			else if(cSlim_ZenToHan_Kana[in_char->fChar[1] - 0x40] == 0){
				out_char->fChar[0] = in_char->fChar[0];
				out_char->fChar[1] = in_char->fChar[1];
				out_char->fBytes = 2;
				out_char->fType = in_char->fType;
			}
			else{
				out_char->fChar[0] = (slim_char)(cSlim_ZenToHan_Kana[in_char->fChar[1] - 0x40] & 0x00ff);
				out_char->fBytes = 1;
				out_char->fType = SLIM_I18NCHAR_TYPE_JP_KANA;
			}
		}
		else{
			out_char->fChar[0] = in_char->fChar[0];
			out_char->fChar[1] = in_char->fChar[1];
			out_char->fBytes = 2;
			out_char->fType = in_char->fType;
		}
		break;
	default:
		break;
	}
}

slim_int
CharSet_ConvertJapanese_ZenkakuToHankaku(void *out_p, slim_split_ss *inout_ss, slim_int in_charset)
{
	TI18NChar zen_char, han_char, euc_char;
	slim_split_ss ss;
	slim_char *write_ptr = out_p;
	slim_int write_len = 0, num;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&han_char, 0, sizeof(TI18NChar));
	slim_memset(&euc_char, 0, sizeof(TI18NChar));
#endif
	ss = *inout_ss;
	while (ss.len > 0){
		switch(in_charset){
		case SLIM_CHARSET_SHIFT_JIS:
			slim_i18n_getch_ja_shift_jis(ss.s, ss.len, &zen_char);
			break;
		case SLIM_CHARSET_EUC_JP:
			slim_i18n_getch_ja_euc(ss.s, ss.len, &euc_char);
			if(euc_char.fBytes < 1){
				zen_char.fBytes = euc_char.fBytes;
				break;
			}
			slim_i18n_convch_ja_euc_to_sjis(&euc_char, &zen_char);
			break;
		default:
			goto exit_while;
		}
			
		if(zen_char.fBytes < 1){
			if(zen_char.fBytes == 0)
				goto exit_while;
			SLIM_SS_FORWARD(ss.s, ss.len, SLIM_ABS(zen_char.fBytes));
			continue;
		}
		SLIM_SS_FORWARD(ss.s, ss.len, zen_char.fBytes);
		slim_i18n_convch_ja_sjis_zenkaku_to_hankaku(&zen_char, &han_char);

		switch(in_charset){
		case SLIM_CHARSET_SHIFT_JIS:
			break;
		case SLIM_CHARSET_EUC_JP:
			slim_i18n_convch_ja_sjis_to_euc(&han_char, &euc_char);
			han_char = euc_char;
			break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		default:
			goto exit_while;
#endif
		}
			
		SLIM_I18N_CONVCH_WRITE_CHAR(write_ptr, &han_char, num);
		write_len += han_char.fBytes;
	}
exit_while:
	inout_ss->len -= ss.len;
	return write_len;
}

/*
 * TI18NChar
 */

#ifndef SLIM_CONFIG_USE_UNICODE_CASE_MAPPING
void
TI18NChar_Japanese_ToLowerOrUpper(TI18NChar *inout_ch, slim_bool in_upper)
{
	slim_int c1;
	TI18NChar one_ch;

	if(inout_ch->fCharSet == SLIM_CHARSET_EUC_JP)
		slim_i18n_convch_ja_euc_to_sjis(inout_ch, &one_ch);
	else
		one_ch = *inout_ch;

	if(one_ch.fType != SLIM_I18NCHAR_TYPE_JP_ZENKAKU)
		return;

	c1 = one_ch.fChar[1];
	if(in_upper){
		switch(one_ch.fChar[0]) {
		case 0x82:	/* fullwidth latin */
			if (0x81 <= c1 && c1 <= 0x9a)
				c1 += 0x60 - 0x81;
			break;
		case 0x83:	/* Greek */
			if (0xbf <= c1 && c1 <= 0xd6)
				c1 += 0x9f - 0xbf;
			break;
		case 0x84:	/* Russian */
			if (0x70 <= c1 && c1 <= 0x7e)
				c1 += 0x40 - 0x70;
			else if (0x80 <= c1 && c1 <= 0x91)
				c1 += 0x4f - 0x80;
			break;
		}
	}else{
		switch(one_ch.fChar[0]) {
		case 0x82:	/* fullwidth latin */
			if (0x60 <= c1 && c1 <= 0x79)
				c1 += 0x81 - 0x60;
			break;
		case 0x83:	/* Greek */
			if (0x9f <= c1 && c1 <= 0xb6)
				c1 += 0xbf - 0x9f;
			break;
		case 0x84:	/* Russian */
			if (0x40 <= c1 && c1 <= 0x4e)
				c1 += 0x70 - 0x40;
			else if (0x4f <= c1 && c1 <= 0x60)
				c1 += 0x80 - 0x4f;
			break;
		}
	}
	one_ch.fChar[1] = (slim_char)c1;
	if(inout_ch->fCharSet == SLIM_CHARSET_EUC_JP)
		slim_i18n_convch_ja_sjis_to_euc(&one_ch, inout_ch);
	else
		*inout_ch = one_ch;
}
#endif

/*
 * CONVERT character
 */


void
slim_i18n_convch_ja_jis7_to_sjis(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_SHIFT_JIS);
	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2)
			break;
		out_char->fChar[0] = (slim_char)(((in_char->fChar[0] + 1) >> 1) + (in_char->fChar[0] < 0x5F ? 0x70 : 0xB0));
		out_char->fChar[1] = (slim_char)(in_char->fChar[1] + (in_char->fChar[0] & 1 ? (in_char->fChar[1] > 0x5F ? 0x20 : 0x1F) : 0x7E));
		out_char->fType = in_char->fType;
		out_char->fBytes = 2;
		break;
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		out_char->fChar[0] = (slim_char)(0x80 | in_char->fChar[0]);
		out_char->fType = in_char->fType;
		out_char->fBytes = 1;
		break;
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
	case SLIM_I18NCHAR_TYPE_JP_C0:
		*out_char = *in_char;
		break;
	default:
		out_char->fBytes = 0;
		out_char->fType = SLIM_I18NCHAR_TYPE_UNKNOWN;
		break;
	}
}

void
slim_i18n_convch_ja_euc_to_sjis(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_byte *write_ptr;

	TI18NChar_Init(out_char, SLIM_CHARSET_SHIFT_JIS);
	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2)
			break;
		if(!(in_char->fChar[0] & 0x80) || !(in_char->fChar[1] & 0x80))
			break;
		in_char->fChar[0] &= 0x7f;
		in_char->fChar[1] &= 0x7f;
		slim_i18n_convch_ja_jis7_to_sjis(in_char, out_char);
		in_char->fChar[0] |= 0x80;
		in_char->fChar[1] |= 0x80;
		break;
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		if(in_char->fBytes < 2)
			break;
		out_char->fChar[0] = in_char->fChar[1];
		out_char->fBytes = 1;
		out_char->fType = in_char->fType;
		break;
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
	case SLIM_I18NCHAR_TYPE_JP_C0:
		*out_char = *in_char;
		break;
	default:
		out_char->fBytes = 0;
		write_ptr = out_char->fChar;
		slim_i18n_convch_write_space(&write_ptr, &(out_char->fBytes), SLIM_CHARSET_SHIFT_JIS);
		out_char->fType = SLIM_I18NCHAR_TYPE_JP_ZENKAKU;
		break;
	}
}


void
slim_i18n_convch_ja_sjis_to_euc(TI18NChar *in_char, TI18NChar *out_char)
{
	slim_int sjis, euc;

	TI18NChar_Init(out_char, SLIM_CHARSET_EUC_JP);

	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2)
			break;
		slim_i18n_convch_ja_sjis_to_jis7(in_char, out_char);
		out_char->fCharSet = SLIM_CHARSET_EUC_JP;
		out_char->fChar[0] |= 0x80;
		out_char->fChar[1] |= 0x80;
		break;
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		out_char->fChar[0] = 0x8E;
		out_char->fChar[1] = in_char->fChar[0];
		out_char->fBytes = 2;
		out_char->fType = in_char->fType;
		break;
	case SLIM_I18NCHAR_TYPE_JP_C0:
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
		*out_char = *in_char;
		break;
	case SLIM_I18NCHAR_TYPE_JP_IBMEXT:
		if (in_char->fBytes < 2)
			break;
		sjis = ((in_char->fChar[0] << 8) & 0xFF00) | (in_char->fChar[1] & 0x00FF);
		if (sjis < 0xFA40 || 0xFC4B < sjis)
			break;
		if (sjis >= 0xFA5C) {			
			if (sjis >= 0xFC40)
				euc = 0xFCE3 + sjis - 0xFC40;
			else if (sjis > 0xFBFC)
				break;
			else if (sjis >= 0xFBBB)
				euc = 0xFCA1 + sjis - 0xFBBB;
			else if (sjis >= 0xFB80)
				euc = 0xFBC4 + sjis - 0xFB80;
			else if (sjis == 0xFB7F)
				break;
			else if (sjis >= 0xFB5C)
				euc = 0xFBA1 + sjis - 0xFB5C;
			else if (sjis >= 0xFB40)
				euc = 0xFAE3 + sjis - 0xFB40;
			else if (sjis > 0xFAFC)
				break;
			else if (sjis >= 0xFABB)
				euc = 0xFAA1 + sjis - 0xFABB;
			else if (sjis >= 0xFA80)
				euc = 0xF9C4 + sjis - 0xFA80;
			else if (sjis == 0xFA7F)
				break;
			else
				euc = 0xF9A1 + sjis - 0xFA5C;
		} else if (sjis == 0xFA5B) {
			euc = 0xADFA;
		} else if (sjis == 0xFA5A) {
			euc = 0xADE4;
		} else if (sjis == 0xFA59) {
			euc = 0xADE2;
		} else if (sjis == 0xFA58) {
			euc = 0xADEA;
		} else if (sjis >= 0xFA54) {
			euc = 0xFCFB + sjis - 0xFA54;
		} else if (sjis >= 0xFA4A) {
			euc = 0xADB5 + sjis - 0xFA4A;
		} else {
			euc = 0xFCF1 + sjis - 0xFA40;
		}
		out_char->fChar[0] = (slim_char)((euc >> 8) & 0x00FF);
		out_char->fChar[1] = (slim_char)(euc & 0x00FF);
		out_char->fCharSet = SLIM_CHARSET_EUC_JP;
		out_char->fBytes = 2;
		out_char->fType = SLIM_I18NCHAR_TYPE_JP_ZENKAKU;
		break;
	default:
		break;
	}
}


void
slim_i18n_convch_ja_jis7_to_euc(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_EUC_JP);

	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2){
			out_char->fBytes = 0;
			break;
		}
		out_char->fChar[0] = (slim_char)(in_char->fChar[0] | 0x80);
		out_char->fChar[1] = (slim_char)(in_char->fChar[1] | 0x80);
		out_char->fType = in_char->fType;
		out_char->fBytes = 2;
		break;
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		out_char->fChar[0] = 0x8E;
		out_char->fChar[1] = (slim_char)(0x80 | in_char->fChar[0]);
		out_char->fType = in_char->fType;
		out_char->fBytes = 2;
		break;
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
	case SLIM_I18NCHAR_TYPE_JP_C0:
		*out_char = *in_char;
		break;
	default:
		out_char->fBytes = 0;
		break;
	}
}


void
slim_i18n_convch_ja_sjis_to_jis7(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_2022_JP);
	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2)
			break;
		out_char->fChar[0] = (slim_char)(((in_char->fChar[0] - (in_char->fChar[0] < 0xA0 ? 0x70 : 0xB0)) << 1) - (in_char->fChar[1] < 0x9F ? 1 : 0));
		out_char->fChar[1] = (slim_char)((in_char->fChar[1] - (in_char->fChar[1] < 0x9F ? (in_char->fChar[1] > 0x7F ? 0x20 : 0x1F) : 0x7E)));
		out_char->fBytes = 2;
		out_char->fType = in_char->fType;
		break;
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
		*out_char = *in_char;
		break;
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		*out_char = *in_char;
		out_char->fChar[0] = (slim_char)(0x7F & in_char->fChar[0]);
		break;
	case SLIM_I18NCHAR_TYPE_JP_C0:
		switch(in_char->fChar[0]){
		case 0x1B: case 0x0E: case 0x0F:
			out_char->fBytes = 0;
			out_char->fType = SLIM_I18NCHAR_TYPE_UNKNOWN;
			break;
		default:
			*out_char = *in_char;
			break;
		}
		break;
	default:
		out_char->fBytes = 0;
		out_char->fType = SLIM_I18NCHAR_TYPE_UNKNOWN;
		break;
	}
}


void
slim_i18n_convch_ja_euc_to_jis7(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_2022_JP);

	switch(in_char->fType){
	case SLIM_I18NCHAR_TYPE_JP_ZENKAKU:
		if(in_char->fBytes < 2)
			break;
		out_char->fChar[0] = (slim_char)(in_char->fChar[0] & 0x7F);
		out_char->fChar[1] = (slim_char)(in_char->fChar[1] & 0x7F);
		out_char->fBytes = 2;
		out_char->fType = in_char->fType;
		break;
	case SLIM_I18NCHAR_TYPE_JP_LATIN:
		*out_char = *in_char;
		break;
	case SLIM_I18NCHAR_TYPE_JP_KANA:
		if(in_char->fBytes < 2)
			break;
		out_char->fChar[0] = (slim_char)(in_char->fChar[1] & 0x7F);
		out_char->fBytes = 1;
		out_char->fType = in_char->fType;
		break;
	case SLIM_I18NCHAR_TYPE_JP_C0:
		switch(in_char->fChar[0]){
		case 0x1B: case 0x0E: case 0x0F:
			out_char->fBytes = 0;
			out_char->fType = SLIM_I18NCHAR_TYPE_UNKNOWN;
			break;
		default:
			*out_char = *in_char;
			break;
		}
		break;
	default:
		out_char->fBytes = 0;
		out_char->fType = SLIM_I18NCHAR_TYPE_UNKNOWN;
		break;
	}
}

/*
 * checkch
 */
#define slim_i18n_is_sjis_kanji_1st(c) ((0x81 <= (c) && (c) <= 0x9F) || (0xE0 <= (c) && (c) <= 0xFC))
#define slim_i18n_is_sjis_kanji_2nd(c) (0x40 <= (c) && (c) <= 0xFC && (c) != 0x7F)
#define slim_i18n_is_sjis_kana(c) (0xA1 <= (c) && (c) <= 0xDF)

#define SLIM_I18N_CHECKCH_ja_shift_jis(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_sjis_kanji_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_sjis_kanji_2nd((s)[1])){\
			*(ob) = 2;\
			if ((s)[0] < 0xF0) \
				*(ot) = SLIM_I18NCHAR_TYPE_JP_ZENKAKU; \
			else if ((s)[0] < 0xFA) \
				*(ot) = SLIM_I18NCHAR_TYPE_JP_PRIVATE; \
			else \
				*(ot) = SLIM_I18NCHAR_TYPE_JP_IBMEXT; \
		}else{\
			*(ob) = -1;\
		}\
	}else if(slim_i18n_is_sjis_kana((s)[0])){\
		*(ob) = 1;\
		*(ot) = SLIM_I18NCHAR_TYPE_JP_KANA;\
	}else{\
		*(ob) = -1;\
	}\
}

slim_int (slim_i18n_checkch_ja_shift_jis)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ja_shift_jis(in_str, in_len, out_type, &num);
	return num;
}

#define slim_i18n_is_euc_kanji_1st(c) (0xA1 <= (c) && (c) <= 0xFE)
#define slim_i18n_is_euc_kanji_2nd(c) slim_i18n_is_euc_kanji_1st((c))
#define slim_i18n_is_euc_kana_1st(c) ((c) == 0x8E)
#define slim_i18n_is_euc_kana_2nd(c) (0xA1 <= (c) && (c) <= 0xDF)
#define slim_i18n_is_euc_0212_1st(c) ((c) == 0x8F)
#define slim_i18n_is_euc_0212_2nd(c) slim_i18n_is_euc_kanji_1st((c))
#define slim_i18n_is_euc_0212_3rd(c) slim_i18n_is_euc_kanji_1st((c))

#define SLIM_I18N_CHECKCH_ja_euc(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_euc_kanji_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_euc_kanji_2nd((s)[1])){\
			*(ob) = 2;\
			*(ot) = SLIM_I18NCHAR_TYPE_JP_ZENKAKU;\
		}else{\
			*(ob) = -1;\
		}\
	}else if(slim_i18n_is_euc_kana_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_euc_kana_2nd((s)[1])){\
			*(ob) = 2;\
			*(ot) = SLIM_I18NCHAR_TYPE_JP_KANA;\
		}else{\
			*(ob) = -1;\
		}\
	}else if(slim_i18n_is_euc_0212_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_euc_0212_2nd((s)[1])){\
			if((l) < 3){\
				*(ob) = 0;\
			}else if(slim_i18n_is_euc_0212_3rd((s)[2])){\
				*(ob) = 3;\
				*(ot) = SLIM_I18NCHAR_TYPE_JP_X0212;\
			}else{\
				*(ob) = -2;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}else{\
		*(ob) = -1;\
	}\
}

slim_int (slim_i18n_checkch_ja_euc)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ja_euc(in_str, in_len, out_type, &num);
	return num;
}

/*
 * getch
 */

void
slim_i18n_getch_ja_shift_jis(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_SHIFT_JIS, SLIM_I18N_CHECKCH_ja_shift_jis,num);
}

void
slim_i18n_getch_ja_euc(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_EUC_JP, SLIM_I18N_CHECKCH_ja_euc,num);
}	

/* ISO-2022-JP */
void
slim_i18n_getch_ja_jis7(slim_byte *in_str, slim_int in_len, TI18NChar *out_char, TISO2022Ctx *inout_ctx)
{
	slim_int num;
	TI18NChar_Init(out_char, SLIM_CHARSET_ISO_2022_JP);

	slim_i18n_getch_iso2022(in_str, in_len, out_char);
	if(out_char->fBytes < 1)
		return;
	switch(out_char->fType){
	case SLIM_I18NCHAR_TYPE_ISO_GL:
		switch(inout_ctx->fGL){
		case SLIM_ISO2022_CHSET_JISX0201_KANA:
			out_char->fType = SLIM_I18NCHAR_TYPE_JP_KANA;
			return;
		case SLIM_ISO2022_CHSET_JISX0208_1978:
		case SLIM_ISO2022_CHSET_JISX0208_1983:
			if(in_len < 2){
				out_char->fBytes = 0;
				return;
			}
			slim_i18n_getch_iso2022(in_str + 1, in_len - 1, out_char);
			if(out_char->fBytes < 1 || out_char->fType != SLIM_I18NCHAR_TYPE_ISO_GL){
				/* illegal second byte */
				out_char->fBytes = -1;
				return;
			}
			out_char->fType = SLIM_I18NCHAR_TYPE_JP_ZENKAKU;
			num = 2;
			SLIM_I18N_GETCH_READ_CHAR(out_char, in_str, num);
			return;
		case SLIM_ISO2022_CHSET_JISX0201_LATIN:
		case SLIM_ISO2022_CHSET_ISO_646:
		default:
			out_char->fType = SLIM_I18NCHAR_TYPE_JP_LATIN;
			return;
		}
	case SLIM_I18NCHAR_TYPE_ISO_CL:
		out_char->fType = SLIM_I18NCHAR_TYPE_JP_C0;
		return;
	case SLIM_I18NCHAR_TYPE_ISO_ESC_G0:
		inout_ctx->fGL = inout_ctx->fG0 = out_char->fSubType;
		return;
	default:
		/* illegal byte */
		out_char->fBytes = -1;
		return;
	}		
}

#endif /* SLIM_CONFIG_USE_JAPANESE */
