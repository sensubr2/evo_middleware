/*
	i18ncjk.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_I18NCJK_H_PRIVATE
#define SLIM_I18NCJK_H_PRIVATE

#ifndef SLIM_CONFIG_USE_JAPANESE
#define CharSet_ConvertJapanese_ZenkakuToHankaku(p,ss,cset) ((p) ? (slim_memcpy((p),(ss)->s,(ss)->len), (ss)->len) : (ss)->len)
#ifndef SLIM_CONFIG_USE_UNICODE_CASE_MAPPING
#define TI18NChar_Japanese_ToLowerOrUpper(ioch, u) ((void)0)
#endif
#endif /* SLIM_CONFIG_USE_JAPANESE */

#ifndef SLIM_CONFIG_USE_UNICODE_CASE_MAPPING
#define TI18NChar_Japanese_ToUpper(ch) TI18NChar_Japanese_ToLowerOrUpper((ch),slim_true)
#define TI18NChar_Japanese_ToLower(ch) TI18NChar_Japanese_ToLowerOrUpper((ch),slim_false)
#endif
#define TISO2022Ctx_JIS_Init(self) TISO2022Ctx_Init((self), SLIM_CHARSET_ISO_2022_JP)

#endif
