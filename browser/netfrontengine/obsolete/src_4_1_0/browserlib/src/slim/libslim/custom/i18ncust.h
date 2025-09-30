/*
	i18ncust.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef I18NCUST_H
#define I18NCUST_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

#define SLIM_I18N_LANGSET_WESTERN_CONV CharSet_ConvertWestern
#define SLIM_I18N_LANGSET_WESTERN_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_JAPANESE
#define SLIM_I18N_LANGSET_JAPANESE_CONV CharSet_ConvertJapanese
#define SLIM_I18N_LANGSET_JAPANESE_GUESS CharSet_GuessJapanese
#else
#define SLIM_I18N_LANGSET_JAPANESE_CONV slim_nil
#define SLIM_I18N_LANGSET_JAPANESE_GUESS slim_nil
#endif

#ifdef SLIM_CONFIG_USE_KOREAN
#define SLIM_I18N_LANGSET_KOREAN_CONV CharSet_ConvertKorean
#define SLIM_I18N_LANGSET_KOREAN_GUESS CharSet_GuessKorean
#else
#define SLIM_I18N_LANGSET_KOREAN_CONV slim_nil
#define SLIM_I18N_LANGSET_KOREAN_GUESS slim_nil
#endif

#ifdef SLIM_CONFIG_USE_SIMPLIFIED_CHINESE
#define SLIM_I18N_LANGSET_SIMPLCHINESE_CONV CharSet_ConvertSimplifiedChinese
#else
#define SLIM_I18N_LANGSET_SIMPLCHINESE_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_SIMPLCHINESE_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_TRADITIONAL_CHINESE
#define SLIM_I18N_LANGSET_TRADCHINESE_CONV CharSet_ConvertTraditionalChinese
#else
#define SLIM_I18N_LANGSET_TRADCHINESE_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_TRADCHINESE_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_BALTIC
#define SLIM_I18N_LANGSET_BALTIC_CONV CharSet_ConvertBaltic
#else
#define SLIM_I18N_LANGSET_BALTIC_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_BALTIC_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_CENTRAL_EUROPEAN
#define SLIM_I18N_LANGSET_CENTRAL_EUROPEAN_CONV CharSet_ConvertCentralEuropean
#else
#define SLIM_I18N_LANGSET_CENTRAL_EUROPEAN_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_CENTRAL_EUROPEAN_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_CYRILLIC
#define SLIM_I18N_LANGSET_CYRILLIC_CONV CharSet_ConvertCyrillic
#else
#define SLIM_I18N_LANGSET_CYRILLIC_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_CYRILLIC_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_GREEK
#define SLIM_I18N_LANGSET_GREEK_CONV CharSet_ConvertGreek
#else
#define SLIM_I18N_LANGSET_GREEK_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_GREEK_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_NORDIC
#define SLIM_I18N_LANGSET_NORDIC_CONV CharSet_ConvertNordic
#else
#define SLIM_I18N_LANGSET_NORDIC_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_NORDIC_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_SOUTH_EUROPEAN
#define SLIM_I18N_LANGSET_SOUTH_EUROPEAN_CONV CharSet_ConvertSouthEuropean
#else
#define SLIM_I18N_LANGSET_SOUTH_EUROPEAN_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_SOUTH_EUROPEAN_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_THAI
#define SLIM_I18N_LANGSET_THAI_CONV CharSet_ConvertThai
#else
#define SLIM_I18N_LANGSET_THAI_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_THAI_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_TURKISH
#define SLIM_I18N_LANGSET_TURKISH_CONV CharSet_ConvertTurkish
#else
#define SLIM_I18N_LANGSET_TURKISH_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_TURKISH_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_ARABIC
#define SLIM_I18N_LANGSET_ARABIC_CONV CharSet_ConvertArabic
#else
#define SLIM_I18N_LANGSET_ARABIC_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_ARABIC_GUESS slim_nil


#ifdef SLIM_CONFIG_USE_HEBREW
#define SLIM_I18N_LANGSET_HEBREW_CONV CharSet_ConvertHebrew
#else
#define SLIM_I18N_LANGSET_HEBREW_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_HEBREW_GUESS slim_nil

#ifdef SLIM_CONFIG_USE_VIETNAMESE
#define SLIM_I18N_LANGSET_VIETNAMESE_CONV CharSet_ConvertVietnamese
#else
#define SLIM_I18N_LANGSET_VIETNAMESE_CONV slim_nil
#endif
#define SLIM_I18N_LANGSET_VIETNAMESE_GUESS slim_nil

#define SLIM_I18N_LANGSET_UNIVERSAL_CONV CharSet_ConvertUniversal
#define SLIM_I18N_LANGSET_UNIVERSAL_GUESS CharSet_GuessUniversal

typedef slim_int (*I18NConvertEncodingProc)(void *, slim_split_ss *, slim_int, slim_int);
typedef slim_int (*I18NGuessCharSetProc)(void *, slim_int, slim_bool, slim_int *);
typedef struct TI18NConvGuessProc_ TI18NConvGuessProc;
struct TI18NConvGuessProc_ {
	I18NConvertEncodingProc fConvertProc;
	I18NGuessCharSetProc fGuessProc;
};

SLIM_END_C_LINKAGE
#endif
