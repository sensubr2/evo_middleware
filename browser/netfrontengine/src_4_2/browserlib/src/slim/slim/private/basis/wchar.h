/*
	wchar.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WCHAR_H_PRIVATE
#define SLIM_WCHAR_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define SLIM_I18N_MBCHAR_MAXLEN SLIM_I18NCHAR_MAXBUFLEN

typedef slim_int slim_wchar;

struct slim_i18n_mbsinfo_ {
	TI18NCharLenInfo charlen_info;
	slim_int charset;
};
typedef struct slim_i18n_mbsinfo_ slim_i18n_mbsinfo;

#define slim_i18n_getmbsinfo(out_info, in_arch_charset)					\
	(TI18NCharLenInfo_Init(&(out_info)->charlen_info, (in_arch_charset)), \
	 (out_info)->charset = (in_arch_charset))

#define slim_i18n_readwchar(out_wc, in_s, in_len, in_info)			\
	(((*(in_s)) >= 0x80) ?											\
	 slim_i18n_readwchar_x((out_wc), (in_s), (in_len), (in_info)) : \
	 ((*(out_wc) = *(in_s), 1)))
#define slim_i18n_writewchar(in_wc, out_s, in_len, in_info) \
	(((in_wc) >= 0x80) ?									\
	 slim_i18n_writewchar_x((in_wc), (out_s), (in_len)) :	\
	 ((*(out_s) = (slim_char)(in_wc)), 1))

#define slim_i18n_wchartouchar(in_wc, in_info)					\
	(((in_wc) >= 0x80) ?										\
	 slim_i18n_wchartouchar_x((in_wc), (in_info)->charset) :	\
	 (slim_int)(in_wc))
#define slim_i18n_uchartowchar(in_uchar, in_info)				\
	(((in_uchar) >= 0x80) ?										\
	 slim_i18n_uchartowchar_x((in_uchar), (in_info)->charset) :	\
	 (slim_wchar)(in_uchar))

#define slim_i18n_uchartolower(in_uchar)	\
	(((in_uchar) >= 0x80) ?					\
	 slim_i18n_uchartolower_x((in_uchar)) :	\
	 (((in_uchar) > 0) ? slim_tolower((in_uchar)) : -1))
#define slim_i18n_uchartoupper(in_uchar)	\
	(((in_uchar) >= 0x80) ?					\
	 slim_i18n_uchartoupper_x((in_uchar)) :	\
	 (((in_uchar) > 0) ? slim_toupper((in_uchar)) : -1))

#define slim_i18n_wchartolower(in_wc, in_info)					\
	(((in_wc) >= 0x80) ?										\
	 slim_i18n_wchartolower_x((in_wc), (in_info)->charset) :	\
	 (((in_wc) > 0) ? slim_toupper((in_wc)) : -1))
#define slim_i18n_wchartoupper(in_wc, in_info)					\
	(((in_wc) >= 0x80) ?										\
	 slim_i18n_wchartoupper_x((in_wc), (in_info)->charset) :	\
	 (((in_wc) > 0) ? slim_toupper((in_wc)) : -1))

#define slim_i18n_uchartoupper_x(in_uchar) \
	(slim_i18n_ucharchangecase((in_uchar), slim_true))
#define slim_i18n_uchartolower_x(in_uchar) \
	(slim_i18n_ucharchangecase((in_uchar), slim_false))
#define slim_i18n_wchartoupper_x(in_wc, in_arch_charset) \
	(slim_i18n_wcharchangecase_x((in_wc), slim_true, (in_arch_charset)))
#define slim_i18n_wchartolower_x(in_wc, in_arch_charset) \
	(slim_i18n_wcharchangecase_x((in_wc), slim_false, (in_arch_charset)))

SLIM_END_C_LINKAGE

#endif /* SLIM_WCHAR_H_PRIVATE */
