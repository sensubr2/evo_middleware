/*
	ucstable.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef UCS_TABLE_H
#define UCS_TABLE_H

#include <slim/libcore.h>
#include <libslim/custom/ucsconf.h>

SLIM_BEGIN_C_LINKAGE

struct TUCS2TableInfo_ {
	slim_short fOffset;
	slim_byte fMin;
	slim_byte fMax;
};
typedef struct TUCS2TableInfo_ TUCS2TableInfo;

/* function */

#define slimUCSUCS2ToXXX(n,oc,func) ( ((n)>>7) ? (func)((n),(oc)) : ((oc)[0] = (slim_char)(n),1) )
#define slimUCSXXXToUCS2(s,len,func) (((len) == 1 && !((s)[0] & 0x80)) ? (s)[0] : (func)((s),(len)) )

/* NOTE: out_char must have at least SLIM_I18NCHAR_MAXBUFLEN bytes. */

#ifdef SLIM_CONFIG_USE_JAPANESE
/* ja */
slim_int ucs_sjis_to_ucs2(slim_byte *in_s, slim_int in_len);
slim_int ucs_ucs2_to_sjis(slim_int in_ucs2, slim_byte *out_char);
#define slimUCSSJISToUCS2(s,len) slimUCSXXXToUCS2((s),(len),ucs_sjis_to_ucs2)
#define slimUCSUCS2ToSJIS(n,oc) slimUCSUCS2ToXXX((n),(oc),ucs_ucs2_to_sjis)
void slim_i18n_convch_ja_ucs2_to_sjis(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_sjis_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ja_ucs2_to_euc_jp(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_euc_jp_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
#endif /* SLIM_CONFIG_USE_JAPANESE */

#ifdef SLIM_CONFIG_USE_KOREAN
slim_int ucs_uhc_to_ucs2(slim_byte *in_s, slim_int in_len);
slim_int ucs_ucs2_to_uhc(slim_int in_ucs2, slim_byte *out_char);
#define slimUCSUHCToUCS2(s,len) slimUCSXXXToUCS2((s),(len),ucs_uhc_to_ucs2)
#define slimUCSUCS2ToUHC(n,oc) slimUCSUCS2ToXXX((n),(oc),ucs_ucs2_to_uhc)
void slim_i18n_convch_ko_ucs2_to_uhc(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_uhc_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ko_ucs2_to_euc_kr(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_euc_kr_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
#endif /* SLIM_CONFIG_USE_KOREAN */

#ifdef SLIM_CONFIG_USE_SIMPLIFIED_CHINESE
/* zh_CN */
slim_int ucs_gbk_to_ucs2(slim_byte *in_s, slim_int in_len);
slim_int ucs_gb18030_to_ucs2(slim_byte *in_s, slim_int in_len);
slim_int ucs_ucs2_to_gbk(slim_int in_ucs2, slim_byte *out_char);
slim_int ucs_ucs2_to_gb18030(slim_int in_ucs2, slim_byte *out_char);
#define slimUCSGBKToUCS2(s,len) slimUCSXXXToUCS2((s),(len),ucs_gbk_to_ucs2)
#define slimUCSGB18030ToUCS2(s,len) slimUCSXXXToUCS2((s),(len),ucs_gb18030_to_ucs2)
#define slimUCSUCS2ToGBK(n,oc) slimUCSUCS2ToXXX((n),(oc),ucs_ucs2_to_gbk)
#define slimUCSUCS2ToGB18030(n,oc) slimUCSUCS2ToXXX((n),(oc),ucs_ucs2_to_gb18030)
void slim_i18n_convch_zh_ucs2_to_gbX(TI18NChar *in_char, TI18NChar *out_char, slim_int in_charset);
void slim_i18n_convch_zh_ucs2_to_gb2312(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_zh_ucs2_to_gbk(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_zh_ucs2_to_gb18030(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_gbX_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
#endif	/* SLIM_CONFIG_USE_SIMPLIFIED_CHINESE */

#ifdef SLIM_CONFIG_USE_TRADITIONAL_CHINESE
/* zh_TW */
slim_int ucs_big5_to_ucs2(slim_byte *in_s, slim_int in_len);
slim_int ucs_ucs2_to_big5(slim_int in_ucs2, slim_byte *out_char);
slim_int ucs_big5_hkscs_to_ucs2(slim_byte *in_s, slim_int in_len);
slim_int ucs_ucs2_to_big5_hkscs(slim_int in_ucs2, slim_byte *out_char);
#define slimUCSBIG5ToUCS2(s,len) slimUCSXXXToUCS2((s),(len),ucs_big5_to_ucs2)
#define slimUCSUCS2ToBIG5(n,oc) slimUCSUCS2ToXXX((n),(oc),ucs_ucs2_to_big5)
#define slimUCSBIG5HKSCSToUCS2(s,len) slimUCSXXXToUCS2((s),(len),ucs_big5_hkscs_to_ucs2)
#define slimUCSUCS2ToBIG5HKSCS(n,oc) slimUCSUCS2ToXXX((n),(oc),ucs_ucs2_to_big5_hkscs)
void slim_i18n_convch_zh_ucs2_to_big5(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_big5_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_zh_ucs2_to_big5_hkscs(TI18NChar *in_char, TI18NChar *out_char);
void slim_i18n_convch_ucs_big5_hkscs_to_ucs2be(TI18NChar *in_char, TI18NChar *out_char);
#endif /* SLIM_CONFIG_USE_TRADITIONAL_CHINESE */

SLIM_END_C_LINKAGE
#endif
