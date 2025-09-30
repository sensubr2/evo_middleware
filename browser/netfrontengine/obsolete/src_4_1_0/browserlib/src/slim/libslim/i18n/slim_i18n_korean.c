/*
	slim_i18n_korean.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_KOREAN

#define SLIM_I18N_CHECKCH_ko_euc_kr(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
		*(ot) = SLIM_I18NCHAR_TYPE_KO_ASCII_ROMAN;\
	}else{\
		if((l) < 2){\
			*(ob) = -1;\
		}else if((0xA0 < s[0] && s[0] < 0xFF) && (0xA0 < s[1] && s[1] < 0xFF)){\
			switch(s[0]){\
			case 0xA2:\
				if(0xE7 < s[1] && s[1] < 0xFF){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xA5:\
				if((0xAA < s[1] && s[1] <= 0xAF) || (0xB9 < s[1] && s[1] <= 0xBF) ||\
					(s[1] == 0xC0) || (0xD8 < s[1] && s[1] <= 0xDF) ||\
					(s[1] == 0xE0) || (0xF8 < s[1] && s[1] < 0xFF)){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xA6:\
				if(0xE4 < s[1] && s[1] < 0xFF){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xA7:\
				if(0xEF < s[1] && s[1] < 0xFF){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xA8:\
				if((s[1] == 0xA5) || (s[1] == 0xA7) || (s[1] == 0xB0)){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xAA:\
				if(0xF3 < s[1] && s[1] < 0xFF){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xAB:\
				if(0xF6 < s[1] && s[1] < 0xFF){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xAC:\
				if(0xF2 < s[1] && s[1] < 0xFF){\
					*(ob) = -1;\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				}\
				break;\
			case 0xAD:\
			case 0xAE:\
			case 0xAF:\
			case 0xC9:\
			case 0xFE:\
				*(ob) = -1;\
				break;\
			default:\
				*(ob) = 2;\
				*(ot) = SLIM_I18NCHAR_TYPE_KO_KSX1001_1992;\
				break;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}\
}

#define SLIM_I18N_CHECKCH_ko_uhc(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
		*(ot) = SLIM_I18NCHAR_TYPE_KO_ASCII_ROMAN;\
	}else{\
		if((l) < 2){\
			*(ob) = -1;\
		}else if(0x80 < s[0] && s[0] < 0xFF){\
			if(0x80 < s[1] && s[1] < 0xFF){\
				if ((0xA0 < s[0] && s[0] < 0xFF) && (0xA0 < s[1] && s[1] < 0xFF)){\
					SLIM_I18N_CHECKCH_ko_euc_kr((s),(l),(ot),(ob));\
				}else{\
					*(ob) = 2;\
					*(ot) = SLIM_I18NCHAR_TYPE_KO_UHC;\
				}\
			}else if((0x40 < s[1] && s[1] < 0x5B) || (0x60 < s[1] && s[1] < 0x7B)){\
				*(ob) = 2;\
				*(ot) = SLIM_I18NCHAR_TYPE_KO_UHC;\
			}else{\
				*(ob) = -1;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}\
}

/* check character */
slim_int (slim_i18n_checkch_ko_euc_kr)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ko_euc_kr(in_str, in_len, out_type, &num);
	return num;
}

slim_int (slim_i18n_checkch_ko_uhc)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_ko_uhc(in_str, in_len, out_type, &num);
	return num;
}

/* get character */
void (slim_i18n_getch_ko_euc_kr)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_EUC_KR, SLIM_I18N_CHECKCH_ko_euc_kr,num);
}

void (slim_i18n_getch_ko_uhc)(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_UHC, SLIM_I18N_CHECKCH_ko_uhc,num);
}

#define SLIM_GUESSKOREAN_CHARSETS 2
#define GuessKorean_IsAmbuiguous(ch)	((ch)->fType == SLIM_I18NCHAR_TYPE_KO_KSX1001_1992)

enum {
	SLIM_GUESSKOREAN_SCORE_AMBIGUOUS = 1,
	SLIM_GUESSKOREAN_SCORE_UHC = 10
};

static void
GuessKorean_Read(slim_split_ss *inout_ss, TI18NGuessCtx *in_ctx)
{
	TI18NChar one_ch;
	slim_int read_len;

	while(inout_ss->len > 0){
		TI18NChar_FastReadString(&one_ch, inout_ss->s, inout_ss->len, in_ctx->fCharSet, &read_len);
		read_len = SLIM_ABS(one_ch.fBytes);
		if(read_len == 0)
			break;
		SLIM_SS_FORWARD(inout_ss->s, inout_ss->len, read_len);
		if(one_ch.fBytes < 0)
			in_ctx->fInvalidBytes += read_len;
		else if(one_ch.fType != SLIM_I18NCHAR_TYPE_KO_ASCII_ROMAN){
			if(in_ctx->fCharSet == SLIM_CHARSET_UHC && one_ch.fType == SLIM_I18NCHAR_TYPE_KO_UHC)
				in_ctx->fCharTypeScore += SLIM_GUESSKOREAN_SCORE_UHC;
			if(GuessKorean_IsAmbuiguous(&one_ch)) {
				in_ctx->fCharTypeScore += SLIM_GUESSKOREAN_SCORE_AMBIGUOUS;
				in_ctx->fAmbiguousBytes += read_len;
			}else{
				in_ctx->fValidBytes += read_len;
			}
		}
	}
}

/* API */
slim_int
CharSet_GuessKorean(void *in_p, slim_int in_len, slim_bool in_eod, slim_int *out_score)
{
	slim_int i, cur_score, survivor_score;
	slim_split_ss ss;
	TI18NGuessCtx guess_ctx[SLIM_GUESSKOREAN_CHARSETS], *survivor;

	TI18NGuessCtx_Init(&guess_ctx[0], SLIM_CHARSET_EUC_KR);
	TI18NGuessCtx_Init(&guess_ctx[1], SLIM_CHARSET_UHC);
	
	if(out_score)
		*out_score = 0;
	for(i=0; i<SLIM_GUESSKOREAN_CHARSETS; i++){
		SLIM_SPLIT_SS_SET(ss, in_p, in_len);
		GuessKorean_Read(&ss, &guess_ctx[i]);
	}

	survivor = slim_nil;
	survivor_score = 0;
	for(i=0; i<SLIM_GUESSKOREAN_CHARSETS; i++){
		cur_score = CharSet_GuessCalcReliability(&guess_ctx[i], in_len);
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

static void
slim_i18n_convch_ko_uhc_to_euc_kr(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_EUC_KR);
	SLIM_ASSERT(in_char->fCharSet == SLIM_CHARSET_UHC);

	if(in_char->fChar[0] & 0x80){	/* check if not ASCII */
		if((in_char->fBytes == 2) && 
			(0xA0 < in_char->fChar[0] && in_char->fChar[0] < 0xFF) && 
			(0xA0 < in_char->fChar[1] && in_char->fChar[1] < 0xFF)){
			slim_memcpy(out_char->fChar, in_char->fChar, in_char->fBytes);
			out_char->fBytes = in_char->fBytes;
		}
	}
	else{ /* ASCII */
		SLIM_ASSERT(in_char->fBytes == 1);
		out_char->fChar[0] = in_char->fChar[0];
		out_char->fBytes = 1;
	}

	return;
}

static void
slim_i18n_convch_ko_euc_kr_to_uhc(TI18NChar *in_char, TI18NChar *out_char)
{
	TI18NChar_Init(out_char, SLIM_CHARSET_UHC);
	SLIM_ASSERT(in_char->fCharSet == SLIM_CHARSET_EUC_KR);
	
	if((in_char->fBytes == 1) || (in_char->fBytes == 2)){
		slim_memcpy(out_char->fChar, in_char->fChar, in_char->fBytes);
		out_char->fBytes = in_char->fBytes;
	}

	return;
}

static slim_int
TI18NString_Korean_Convert(TI18NString *self, slim_int *out_read_len, slim_byte *out_buf, slim_int in_dest_charset)
{
	slim_int read_len, written_len, num;
	slim_byte *ptr;
	TI18NChar from_ch, to_ch;
	TI18NStringIterator itr;

	if(!out_buf){
		/* return enough size to hold converted octets */
		slim_int chars, max_bytes;

		max_bytes = TCharSetInfo_MaxLength(CharSetInfo_IDToInfo(in_dest_charset));
		if(max_bytes == 0)
			return SLIM_E_NOTFOUND;
		*out_read_len = TI18NString_Bytes(self);
		chars = TI18NString_Chars(self);
		return max_bytes * chars;
	}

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
		if(in_dest_charset == SLIM_CHARSET_EUC_KR){
			slim_i18n_convch_ko_uhc_to_euc_kr(&from_ch, &to_ch);
		}else{
			slim_i18n_convch_ko_euc_kr_to_uhc(&from_ch, &to_ch);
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
CharSet_ConvertKorean(void *out_p, slim_split_ss *inout_ss, slim_int in_to_charset, slim_int in_from_charset)
{
	TI18NString str;

	SLIM_ASSERT(in_to_charset == SLIM_CHARSET_EUC_KR || in_to_charset == SLIM_CHARSET_UHC);
	SLIM_ASSERT(in_from_charset == SLIM_CHARSET_EUC_KR || in_from_charset == SLIM_CHARSET_UHC);
	SLIM_ASSERT(in_from_charset != in_to_charset);

	TI18NString_Init(&str, inout_ss->s, inout_ss->len, in_from_charset);
	return TI18NString_Korean_Convert(&str, &inout_ss->len, out_p, in_to_charset);
}

#endif /* SLIM_CONFIG_USE_KOREAN */
