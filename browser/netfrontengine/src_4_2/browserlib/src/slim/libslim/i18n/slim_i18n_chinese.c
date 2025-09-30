/*
	slim_i18n_chinese.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_SIMPLIFIED_CHINESE 

/* zh_CN */
slim_int
CharSet_ConvertSimplifiedChinese(void *out_p, slim_split_ss *inout_ss, slim_int in_charset_out, slim_int in_charset_in)
{
	SLIM_ASSERT(in_charset_out == SLIM_CHARSET_GB2312 || in_charset_out == SLIM_CHARSET_GBK || in_charset_out == SLIM_CHARSET_GB18030);
	SLIM_ASSERT(in_charset_in == SLIM_CHARSET_GB2312 || in_charset_in == SLIM_CHARSET_GBK || in_charset_in == SLIM_CHARSET_GB18030);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	slim_memcpy(out_p, inout_ss->s, inout_ss->len);
	return inout_ss->len;
}

#define slim_i18n_is_gb2312_1st(c) ((c) >= 0xA1 && (c) <= 0xFE)
#define slim_i18n_is_gb2312_2nd(c) slim_i18n_is_gb2312_1st((c))
#define slim_i18n_is_gb2312(c1,c2)	(slim_i18n_is_gb2312_1st((c1)) && slim_i18n_is_gb2312_2nd((c2)))
#define slim_i18n_is_gbk_1st(c) ((c) >= 0x81 && (c) <= 0xFE)
#define slim_i18n_is_gbk_2nd(c) ((c) >= 0x40 && (c) <= 0xFE && (c) != 0x7F)
#define slim_i18n_is_gb18030_1st(c) (slim_i18n_is_gbk_1st((c)))
#define slim_i18n_is_gb18030_2nd(c) ((c) >= 0x30 && (c) <= 0x39)
#define slim_i18n_is_gb18030_3rd(c) (slim_i18n_is_gbk_1st((c)))
#define slim_i18n_is_gb18030_4th(c) (slim_i18n_is_gb18030_2nd((c)))

#define SLIM_I18N_CHECKCH_zh_gb2312(s,l,ot,ob) \
{ \
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_gb2312_1st((s)[0])){\
		if((l) < 2){\
			*(ob) =  0;\
		}else if(slim_i18n_is_gb2312_2nd((s)[1])){\
			*(ot) = SLIM_I18NCHAR_TYPE_zhCN_GB2312;\
			*(ob) = 2;\
		}else{\
			*(ob) = -1;\
		}\
	}else{\
		*(ob) = -1;\
	}\
}

#define SLIM_I18N_CHECKCH_zh_gbk(s,l,ot,ob) \
{ \
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_gbk_1st((s)[0])){\
		if((l) < 2){\
			*(ob) =  0;\
		}else if(slim_i18n_is_gbk_2nd((s)[1])){\
			if(slim_i18n_is_gb2312((s)[0], (s)[1])){\
				*(ot) = SLIM_I18NCHAR_TYPE_zhCN_GB2312;\
			}else{\
				*(ot) = SLIM_I18NCHAR_TYPE_zhCN_GBK;\
			}\
			*(ob) = 2;\
		}else{\
			*(ob) = -1;\
		}\
	}else if((s)[0] == 0x80 || (s)[0] == 0xFF){\
		*(ot) = SLIM_I18NCHAR_TYPE_zhCN_1BYTE;\
		*(ob) = 1;\
	}else{\
		*(ob) = -1;\
	}\
}

#define SLIM_I18N_CHECKCH_zh_gb18030(s,l,ot,ob) \
{ \
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_gbk_1st((s)[0])){\
		if((l) < 2){\
			*(ob) =  0;\
		}else if(slim_i18n_is_gbk_2nd((s)[1])){\
			if(slim_i18n_is_gb2312((s)[0], (s)[1])){\
				*(ot) = SLIM_I18NCHAR_TYPE_zhCN_GB2312;\
			}else{\
				*(ot) = SLIM_I18NCHAR_TYPE_zhCN_GBK;\
			}\
			*(ob) = 2;\
		}else if(slim_i18n_is_gb18030_2nd((s)[1])){\
			if((l) < 3){\
				*(ob) = 0;\
			}else if(slim_i18n_is_gb18030_3rd((s)[2])){\
				if((l) < 4){\
					*(ob) = 0;\
				}else if(slim_i18n_is_gb18030_4th((s)[3])){\
					*(ot) = SLIM_I18NCHAR_TYPE_zhCN_GB18030;\
					*(ob) = 4;\
				}else{\
					*(ob) = -3;\
				}\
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

slim_int (slim_i18n_checkch_zh_gb2312)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_zh_gb2312(in_str, in_len, out_type, &num);
	return num;
}

slim_int (slim_i18n_checkch_zh_gbk)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_zh_gbk(in_str, in_len, out_type, &num);
	return num;
}

slim_int (slim_i18n_checkch_zh_gb18030)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_zh_gb18030(in_str, in_len, out_type, &num);
	return num;
}

void
slim_i18n_getch_zh_gb2312(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_GB2312, SLIM_I18N_CHECKCH_zh_gb2312, num);
}

void
slim_i18n_getch_zh_gbk(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_GBK, SLIM_I18N_CHECKCH_zh_gbk,num);
}

void
slim_i18n_getch_zh_gb18030(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_GB18030, SLIM_I18N_CHECKCH_zh_gb18030,num);
}

#endif /* SLIM_CONFIG_USE_SIMPLIFIED_CHINESE */

#ifdef SLIM_CONFIG_USE_TRADITIONAL_CHINESE

/* zh_TW */
slim_int
CharSet_ConvertTraditionalChinese(void *out_p, slim_split_ss *inout_ss, slim_int in_charset_out, slim_int in_charset_in)
{
	SLIM_ASSERT(in_charset_out == SLIM_CHARSET_BIG5 || in_charset_out == SLIM_CHARSET_BIG5_HKSCS);
	SLIM_ASSERT(in_charset_in == SLIM_CHARSET_BIG5 || in_charset_in == SLIM_CHARSET_BIG5_HKSCS);

	if (out_p == slim_nil)
		return inout_ss->len;	/* return enough size to hold converted octets */

	slim_memcpy(out_p, inout_ss->s, inout_ss->len);
	return inout_ss->len;
}

/* getch */

#define slim_i18n_is_big5_1st(c) ((c) >= 0xA1 && (c) <= 0xFE)
#define slim_i18n_is_big5_2nd(c) (((c) >= 0x40 && (c) <= 0x7E) || slim_i18n_is_big5_1st((c)))
#define slim_i18n_is_big5_eten_ext(c1, c2) (((c1) == 0xC6 && slim_i18n_is_big5_1st((c2))) || ((c1) == 0xC7 && slim_i18n_is_big5_2nd((c2))) || ((c1) == 0xF9 && (c2) >= 0xD6 && (c2) <= 0xFE) )
#define slim_i18n_is_big5_hkscs_1st(c) ((c) >= 0x81 && (c) <= 0xFE)
#define slim_i18n_is_big5_hkscs_2nd(c) (((c) >= 0x40 && (c) <= 0x7E) || ((c) >= 0xA1 && (c) <= 0xFE))
#define slim_i18n_is_big5_hkscs(c1, c2) ((((c1) >= 0x85 && (c1) <= 0x8D) && ((c2) >= 0x40)) || (((c1) >= 0x8E && (c1) <= 0xA0) && ((c2) >= 0x40)) || (((c1) >= 0xC6 && (c1) <= 0xC8) && ((c2) >= 0xA1)) || (((c1) >= 0xFA && (c1) <= 0xFE) && ((c2) >= 0x40)))

#define SLIM_I18N_CHECKCH_zh_big5(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_big5_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_big5_2nd((s)[1])){\
			*(ob) = 2;\
			if(slim_i18n_is_big5_eten_ext((s)[0], (s)[1])){\
				*(ot) = SLIM_I18NCHAR_TYPE_zhTW_BIG5_ETen;\
			}else{\
				*(ot) = SLIM_I18NCHAR_TYPE_zhTW_BIG5;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}else{\
		*(ob) = -1;\
	}\
}

#define SLIM_I18N_CHECKCH_zh_big5_hkscs(s,l,ot,ob) \
{\
	if((l) < 1){\
		*(ob) = 0;\
	}else if((s)[0] < 0x80){\
		*(ob) = slim_i18n_checkch_en_us_ascii((s),(l),(ot));\
	}else if(slim_i18n_is_big5_hkscs_1st((s)[0])){\
		if((l) < 2){\
			*(ob) = 0;\
		}else if(slim_i18n_is_big5_hkscs_2nd((s)[1])){\
			*(ob) = 2;\
			if(slim_i18n_is_big5_hkscs((s)[0], (s)[1])){\
				*(ot) = SLIM_I18NCHAR_TYPE_zhTW_BIG5;\
			}\
		}else{\
			*(ob) = -1;\
		}\
	}else{\
		*(ob) = -1;\
	}\
}


slim_int (slim_i18n_checkch_zh_big5)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_zh_big5(in_str, in_len, out_type, &num);
	return num;
}

void
slim_i18n_getch_zh_big5(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_BIG5, SLIM_I18N_CHECKCH_zh_big5,num);
}

slim_int (slim_i18n_checkch_zh_big5_hkscs)(slim_byte *in_str, slim_int in_len, slim_int *out_type)
{
	slim_int num;
	SLIM_I18N_CHECKCH_zh_big5_hkscs(in_str, in_len, out_type, &num);
	return num;
}

void
slim_i18n_getch_zh_big5_hkscs(slim_byte *in_str, slim_int in_len, TI18NChar *out_char)
{
	slim_int num;
	SLIM_I18N_GETCH_ANY(in_str, in_len, out_char, SLIM_CHARSET_BIG5_HKSCS, SLIM_I18N_CHECKCH_zh_big5_hkscs,num);
}




#endif /* SLIM_CONFIG_USE_TRADITIONAL_CHINESE */
