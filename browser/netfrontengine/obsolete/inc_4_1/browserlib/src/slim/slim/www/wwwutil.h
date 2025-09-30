/*
	wwwutil.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_WWWUTIL_H
#define SLIM_WWW_WWWUTIL_H

#include <slim/token/imtid.h>

SLIM_BEGIN_C_LINKAGE

/*                 */
/* frameset schema */
/*                 */
enum {
	SLIM_FRAMESCHEMA_PIXEL,
	SLIM_FRAMESCHEMA_PERCENT,
	SLIM_FRAMESCHEMA_STAR,
	SLIM_FRAMESCHEMA_UNITS
};

struct TFrameSchema_ {
	slim_int fAbstractSize;
	slim_int fAbstractSizeUnit;
	TColor fBorderColor;
	slim_bool fNoResize;
	slim_bool fFrameBorderStyle;
	slim_int fVirtualPixelSize;
	slim_int fPixelSize;
};
typedef struct TFrameSchema_ TFrameSchema;

struct TFrameSetSchema_ {
	slim_bool fUsePixelSize;
	slim_int fCols, fRows;
	slim_int fBorderSize;
	TFrameSchema fFrameSchema[16];
		/* variable length; [0..fCols-1] represents column schema and [fCols..fCols+fRows-1] represents row schema */
};

/* API */

#define TFrameSetSchema_ToPixelSize(self, w, h) (TFrameSetSchema_ToPixelSizeX((self),(w),(h),(w),(h)))
#define TFrameSetSchema_Repartition(self, index, delta, size, vertical) (TFrameSetSchema_RepartitionX((self),(index),(delta),(size),(size),(vertical)))
#define TFrameSetSchema_ToAbstractSize(self, size, vertical) (TFrameSetSchema_ToAbstractSizeX((self),(size),(size),(vertical)))

#define TFrameSetSchema_ToPixelSizeOnVirtualGeometry(self, w, h, vw, vh) (TFrameSetSchema_ToPixelSizeX((self),(w),(h),(vw),(vh)))
#define TFrameSetSchema_RepartitionOnVirtualGeometry(self, index, delta, size, vsize, vertical) (TFrameSetSchema_RepartitionX((self),(index),(delta),(size),(vsize),(vertical)))
#define TFrameSetSchema_ToAbstractSizeOnVirtualGeometry(self, size, vsize, vertical) (TFrameSetSchema_ToAbstractSizeX((self),(size),(vsize),(vertical)))

/*               */
/* frameset info */
/*               */

struct TFrameInfo_ {
	TColor fBorderColor;
	slim_bool fNoResize;
	slim_bool fFrameBorderStyle;
};
typedef struct TFrameInfo_ TFrameInfo;

struct TFrameSetInfo_ {
	TFixedString fRowsStr;
	TFixedString fColsStr;
	slim_int fCols, fRows;
	slim_int fBorderWidth;
	slim_handle fFrameInfoHandle;
		/* TFrameInfo fFrameInfo[]; */
		/* variable length; [0..fCols-1] represents column schema and [fCols..fCols+fRows-1] represents row schema */
};
typedef struct TFrameSetInfo_ TFrameSetInfo; 

enum {
	SLIM_INPUTMODE_UNKNOWN = -1,

	SLIM_INPUTMODE_MODIFIER_LOWERCASE = SLIM_TKID_IMT_lowerCase,
	SLIM_INPUTMODE_MODIFIER_UPPERCASE = SLIM_TKID_IMT_upperCase,
	SLIM_INPUTMODE_MODIFIER_TITLECASE = SLIM_TKID_IMT_titleCase,
	SLIM_INPUTMODE_MODIFIER_STARTUPPER = SLIM_TKID_IMT_startUpper,
	SLIM_INPUTMODE_MODIFIER_DIGITS = SLIM_TKID_IMT_digits,
	SLIM_INPUTMODE_MODIFIER_SYMBOLS = SLIM_TKID_IMT_symbols,
	SLIM_INPUTMODE_MODIFIER_PREDICTON = SLIM_TKID_IMT_predictOn,
	SLIM_INPUTMODE_MODIFIER_PREDICTOFF = SLIM_TKID_IMT_predictOff,
	SLIM_INPUTMODE_MODIFIER_HALFWIDTH = SLIM_TKID_IMT_halfWidth,
	SLIM_INPUTMODE_SCRIPT_ARABIC = SLIM_TKID_IMT_arabic,
	SLIM_INPUTMODE_SCRIPT_ARMENIAN = SLIM_TKID_IMT_armenian,
	SLIM_INPUTMODE_SCRIPT_BENGALI = SLIM_TKID_IMT_bengali,
	SLIM_INPUTMODE_SCRIPT_BOPOMOFO = SLIM_TKID_IMT_bopomofo,
	SLIM_INPUTMODE_SCRIPT_BRAILLE = SLIM_TKID_IMT_braille,
	SLIM_INPUTMODE_SCRIPT_BUHID = SLIM_TKID_IMT_buhid,
	SLIM_INPUTMODE_SCRIPT_CANADIANABORIGINAL = SLIM_TKID_IMT_canadianAboriginal,
	SLIM_INPUTMODE_SCRIPT_CHEROKEE = SLIM_TKID_IMT_cherokee,
	SLIM_INPUTMODE_SCRIPT_CYRILLIC = SLIM_TKID_IMT_cyrillic,
	SLIM_INPUTMODE_SCRIPT_DESERET = SLIM_TKID_IMT_deseret,
	SLIM_INPUTMODE_SCRIPT_DEVANAGARI = SLIM_TKID_IMT_devanagari,
	SLIM_INPUTMODE_SCRIPT_ETHIOPIC = SLIM_TKID_IMT_ethiopic,
	SLIM_INPUTMODE_SCRIPT_GEORGIAN = SLIM_TKID_IMT_georgian,
	SLIM_INPUTMODE_SCRIPT_GREEK = SLIM_TKID_IMT_greek,
	SLIM_INPUTMODE_SCRIPT_GOTHIC = SLIM_TKID_IMT_gothic,
	SLIM_INPUTMODE_SCRIPT_GUJARATI = SLIM_TKID_IMT_gujarati,
	SLIM_INPUTMODE_SCRIPT_GURMUKHI = SLIM_TKID_IMT_gurmukhi,
	SLIM_INPUTMODE_SCRIPT_HAN = SLIM_TKID_IMT_han,
	SLIM_INPUTMODE_SCRIPT_HANGUL = SLIM_TKID_IMT_hangul,
	SLIM_INPUTMODE_SCRIPT_HANJA = SLIM_TKID_IMT_hanja,
	SLIM_INPUTMODE_SCRIPT_HANUNOO = SLIM_TKID_IMT_hanunoo,
	SLIM_INPUTMODE_SCRIPT_HEBREW = SLIM_TKID_IMT_hebrew,
	SLIM_INPUTMODE_SCRIPT_HIRAGANA = SLIM_TKID_IMT_hiragana,
	SLIM_INPUTMODE_SCRIPT_IPA = SLIM_TKID_IMT_ipa,
	SLIM_INPUTMODE_SCRIPT_KANJI = SLIM_TKID_IMT_kanji,
	SLIM_INPUTMODE_SCRIPT_KANNADA = SLIM_TKID_IMT_kannada,
	SLIM_INPUTMODE_SCRIPT_KATAKANA = SLIM_TKID_IMT_katakana,
	SLIM_INPUTMODE_SCRIPT_KHMER = SLIM_TKID_IMT_khmer,
	SLIM_INPUTMODE_SCRIPT_LAO = SLIM_TKID_IMT_lao,
	SLIM_INPUTMODE_SCRIPT_LATIN = SLIM_TKID_IMT_latin,
	SLIM_INPUTMODE_SCRIPT_MALAYALAM = SLIM_TKID_IMT_malayalam,
	SLIM_INPUTMODE_SCRIPT_MATH = SLIM_TKID_IMT_math,
	SLIM_INPUTMODE_SCRIPT_MONGOLIAN = SLIM_TKID_IMT_mongolian,
	SLIM_INPUTMODE_SCRIPT_MYANMAR = SLIM_TKID_IMT_myanmar,
	SLIM_INPUTMODE_SCRIPT_OGHAM = SLIM_TKID_IMT_ogham,
	SLIM_INPUTMODE_SCRIPT_OLDITALIC = SLIM_TKID_IMT_oldItalic,
	SLIM_INPUTMODE_SCRIPT_ORIYA = SLIM_TKID_IMT_oriya,
	SLIM_INPUTMODE_SCRIPT_RUNIC = SLIM_TKID_IMT_runic,
	SLIM_INPUTMODE_SCRIPT_SIMPLIFIEDHANZI = SLIM_TKID_IMT_simplifiedHanzi,
	SLIM_INPUTMODE_SCRIPT_SINHALA = SLIM_TKID_IMT_sinhala,
	SLIM_INPUTMODE_SCRIPT_SYRIAC = SLIM_TKID_IMT_syriac,
	SLIM_INPUTMODE_SCRIPT_TAGALOG = SLIM_TKID_IMT_tagalog,
	SLIM_INPUTMODE_SCRIPT_TAGBANWA = SLIM_TKID_IMT_tagbanwa,
	SLIM_INPUTMODE_SCRIPT_TAMIL = SLIM_TKID_IMT_tamil,
	SLIM_INPUTMODE_SCRIPT_TELUGU = SLIM_TKID_IMT_telugu,
	SLIM_INPUTMODE_SCRIPT_THAANA = SLIM_TKID_IMT_thaana,
	SLIM_INPUTMODE_SCRIPT_THAI = SLIM_TKID_IMT_thai,
	SLIM_INPUTMODE_SCRIPT_TIBETAN = SLIM_TKID_IMT_tibetan,
	SLIM_INPUTMODE_SCRIPT_TRADITIONALHANZI = SLIM_TKID_IMT_traditionalHanzi,
	SLIM_INPUTMODE_SCRIPT_USER = SLIM_TKID_IMT_user,
	SLIM_INPUTMODE_SCRIPT_YI = SLIM_TKID_IMT_yi,

	SLIM_INPUTMODE_URI,

	SLIM_INPUTMODE_TOKENS
};
SLIM_END_C_LINKAGE

#endif
