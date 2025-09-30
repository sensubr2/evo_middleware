/*
	slim_style.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htcl.h>
#include <slim/private/token/csssc.h>

/* variable */

SLIM_ROM slim_int cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_TYPES] = {
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Object), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Enum), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Scalar), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Scalar), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Scalar), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Scalar), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Scalar), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Pointer), SLIM_CONFIG_CC_STRUCTALIGN),

#ifdef 	SLIM_CONFIG_CSS_NAV
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_PointerPair), SLIM_CONFIG_CC_STRUCTALIGN),
#endif	

	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_Pointer), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_ScalarPair), SLIM_CONFIG_CC_STRUCTALIGN),
	SLIM_ROUNDUP_P2(sizeof(TStyleTuple_ClipRect), SLIM_CONFIG_CC_STRUCTALIGN),
};

#define SLIM_STYLEINFO_LEFTRIGHTTOPBOTTOM	(SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_NONTRIVIAL_EFFECT|SLIM_STYLEINFO_DIMENSION)
#define SLIM_STYLEINFO_MARGIN				(SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_DIMENSION)
#define SLIM_STYLEINFO_BORDER_WIDTH			(SLIM_STYLEINFO_NONTRIVIAL_INITVAL|SLIM_STYLEINFO_NONTRIVIAL_EFFECT|SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_DIMENSION)
#define SLIM_STYLEINFO_BORDER_STYLE			(SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_NONTRIVIAL_EFFECT|SLIM_STYLEINFO_DIMENSION)
#define SLIM_STYLEINFO_PADDING				(SLIM_STYLEINFO_NEED_REPAGEMAKE|SLIM_STYLEINFO_DIMENSION)
#define SLIM_STYLEINFO_WIDTHHEIGHT			(SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_DIMENSION)
#define SLIM_STYLEINFO_OUTLINE_STYLE		(SLIM_STYLEINFO_NONTRIVIAL_EFFECT|SLIM_STYLEINFO_OUTLINE)
#define SLIM_STYLEINFO_OUTLINE_WIDTH		(SLIM_STYLEINFO_NONTRIVIAL_EFFECT|SLIM_STYLEINFO_OUTLINE)
#define SLIM_STYLEINFO_OUTLINE_OFFSET		(SLIM_STYLEINFO_NONTRIVIAL_EFFECT|SLIM_STYLEINFO_OUTLINE)

SLIM_PRIVATE TStyleInfo SLIM_ROM cSlim_StyleInfo[SLIM_STYLE_NAMES] = {
	/* SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SCROLL, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_BACKGROUND_COLOR */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_STYLE_ENUM_ANON, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_BACKGROUND_IMAGE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_BACKGROUND_POSITION */
	{SLIM_STYLE_TUPLE_SCALARPAIR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_BACKGROUND_REPEAT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_REPEAT, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_BORDER_COLLAPSE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_COLLAPSE, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_BORDER_SPACING */ /* Ugh!: incompatible with CSS2 */ /* initial value depends on border-collapse: */
	{SLIM_STYLE_TUPLE_SCALARPAIR, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_BORDER_TOP_COLOR */ /* initial value depends on color: */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_BORDER_RIGHT_COLOR */ /* initial value depends on color: */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_BORDER_BOTTOM_COLOR */ /* initial value depends on color: */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_BORDER_LEFT_COLOR */ /* initial value depends on color: */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_BORDER_TOP_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_BORDER_STYLE},
	/* SLIM_STYLE_NAME_BORDER_RIGHT_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_BORDER_STYLE},
	/* SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_BORDER_STYLE},
	/* SLIM_STYLE_NAME_BORDER_LEFT_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_BORDER_STYLE},
	/* SLIM_STYLE_NAME_BORDER_TOP_WIDTH */ /* initial value depends on border-top-style: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_BORDER_WIDTH},
	/* SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH */ /* initial value depends on border-right-style: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_BORDER_WIDTH},
	/* SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH */ /* initial value depends on border-bottom-style: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_BORDER_WIDTH},
	/* SLIM_STYLE_NAME_BORDER_LEFT_WIDTH */ /* initial value depends on border-left-style: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_BORDER_WIDTH},
	/* SLIM_STYLE_NAME_BOTTOM */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_LEFTRIGHTTOPBOTTOM},
	/* SLIM_STYLE_NAME_BOX_SIZING */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_CONTENT_BOX, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_CAPTION_SIDE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_TOP, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_CLEAR */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_CLIP */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_COLOR */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_HEX, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_TOBEINHERITED},
	/* SLIM_STYLE_NAME_CONTENT */
	{SLIM_STYLE_TUPLE_STRING, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_COUNTER_INCREMENT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_COUNTER_RESET */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_CURSOR */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_TOBEINHERITED},
	/* SLIM_STYLE_NAME_DIRECTION */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_LTR, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_DISPLAY */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INLINE, SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_NEED_REPAGEMAKE},
	/* SLIM_STYLE_NAME_EMPTY_CELLS */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SHOW, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_FLOAT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_NEED_REPAGEMAKE},
	/* SLIM_STYLE_NAME_FONT_FAMILY */
	{SLIM_STYLE_TUPLE_STRING, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_SIZE */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_SIZE_ADJUST */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_STRETCH */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_VARIANT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_WEIGHT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_FONT_HEIGHT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_HEIGHT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_WIDTHHEIGHT},
	/* SLIM_STYLE_NAME_LEFT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_LEFTRIGHTTOPBOTTOM},
	/* SLIM_STYLE_NAME_LETTER_SPACING */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_LINE_HEIGHT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_LIST_STYLE_IMAGE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_LIST_STYLE_POSITION */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_OUTSIDE, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_LIST_STYLE_TYPE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_DISC, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MARGIN_TOP */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_MARGIN},
	/* SLIM_STYLE_NAME_MARGIN_RIGHT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_MARGIN},
	/* SLIM_STYLE_NAME_MARGIN_BOTTOM */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_MARGIN},
	/* SLIM_STYLE_NAME_MARGIN_LEFT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_MARGIN},
	/* SLIM_STYLE_NAME_MARKER_OFFSET */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MARQUEE_DIRECTION */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_REVERSE, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_MARQUEE_PLAY_COUNT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_MARQUEE_SPEED */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_MARQUEE_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SCROLL, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_MAX_HEIGHT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_WIDTHHEIGHT},
	/* SLIM_STYLE_NAME_MAX_WIDTH */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_WIDTHHEIGHT},
	/* SLIM_STYLE_NAME_MIN_HEIGHT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_WIDTHHEIGHT},
	/* SLIM_STYLE_NAME_MIN_WIDTH */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_WIDTHHEIGHT},
	/* SLIM_STYLE_NAME_OPACITY */
	{SLIM_STYLE_TUPLE_FLOAT, SLIM_STYLE_UNIT_NONE, SLIM_STYLE_ENUM_ANON, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_OUTLINE_COLOR */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_INVERT, SLIM_STYLEINFO_OUTLINE},
	/* SLIM_STYLE_NAME_OUTLINE_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_OUTLINE_STYLE},
	/* SLIM_STYLE_NAME_OUTLINE_WIDTH */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_OUTLINE_WIDTH},
	/* SLIM_STYLE_NAME_OUTLINE_OFFSET */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_OUTLINE_OFFSET},
	/* SLIM_STYLE_NAME_OVERFLOW_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_OVERFLOW_X */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_VISIBLE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_OVERFLOW_Y */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_VISIBLE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_PADDING_TOP */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_PADDING},
	/* SLIM_STYLE_NAME_PADDING_RIGHT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_PADDING},
	/* SLIM_STYLE_NAME_PADDING_BOTTOM */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_PADDING},
	/* SLIM_STYLE_NAME_PADDING_LEFT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_PADDING},
	/* SLIM_STYLE_NAME_POSITION */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_STATIC, SLIM_STYLEINFO_NEED_REFORMAT|SLIM_STYLEINFO_NEED_REPAGEMAKE},
	/* SLIM_STYLE_NAME_QUOTES */ /* Ugh!: initial value should be a string */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_RIGHT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_LEFTRIGHTTOPBOTTOM},
	/* SLIM_STYLE_NAME_TABLE_LAYOUT */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_TEXT_ALIGN */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_LEFT, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_TEXT_DECORATION */
	{SLIM_STYLE_TUPLE_BITFLAG, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_TEXT_INDENT */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_TEXT_SHADOW */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_TEXT_TRANSFORM */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_TOP */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_LEFTRIGHTTOPBOTTOM},
	/* SLIM_STYLE_NAME_UNICODE_BIDI */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_VERTICAL_ALIGN */ /* Ugh!: SLIM_STYLE_ENUM_MIDDLE for TBODY TROW TCELL */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_BASELINE, SLIM_STYLEINFO_NONTRIVIAL_INITVAL|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_VISIBILITY */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_TOBEINHERITED},
	/* SLIM_STYLE_NAME_WHITE_SPACE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_WIDTH */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_STYLEINFO_WIDTHHEIGHT},
	/* SLIM_STYLE_NAME_WORD_SPACING */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_STYLEINFO_TOBEINHERITED|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_X_LINE_COLOR */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_COLOR, SLIM_STYLE_COLOR_NONE, SLIM_STYLE_ENUM_NONE, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_X_MARQUEE_INCREMENT */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_MAX_MARGIN_TOP */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_MARGIN_RIGHT */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_MARGIN_BOTTOM */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_MARGIN_LEFT */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_PADDING_TOP */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_PADDING_RIGHT */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_PADDING_BOTTOM */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_MAX_PADDING_LEFT */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_X_TABLE_RULES */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_X_TEXT_STATE */ /* Ugh!: */
	{SLIM_STYLE_TUPLE_BITFLAG, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_Z_INDEX */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_AUTO, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_WAP_MARQUEE_STYLE */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_SCROLL, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_WAP_MARQUEE_LOOP */
	{SLIM_STYLE_TUPLE_INTEGER, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NONTRIVIAL_INITVAL},
	/* SLIM_STYLE_NAME_WAP_MARQUEE_DIR */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_RTL, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_WAP_MARQUEE_SPEED */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NORMAL, SLIM_FLAG_NONE},
	/* SLIM_STYLE_NAME_WAP_ACCESSKEY */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NONTRIVIAL_INITVAL|SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_WAP_INPUT_FORMAT */
	{SLIM_STYLE_TUPLE_STRING, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_ANON, SLIM_STYLEINFO_NEED_REFORMAT},
	/* SLIM_STYLE_NAME_WAP_INPUT_REQUIRED */
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	/* SLIM_STYLE_NAME_INPUT_FORMAT */ /*(wildcat 20100125) for SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT*/
	{SLIM_STYLE_TUPLE_ENUM, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLEINFO_NEED_REFORMAT},
#endif /* SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT */
};

#ifdef SLIM_CONFIG_DEBUG
SLIM_ROM char * SLIM_ROM cSlim_Style_DebugStringOfName[SLIM_STYLE_NAMES + 1] = {
	"background-attachment", "background-color", "background-image", "background-position", "background-repeat",
	"border-collapse", "border-spacing", "border-top-color", "border-right-color", "border-bottom-color",
	"border-left-color", "border-top-style", "border-right-style", "border-bottom-style", "border-left-style",
	"border-top-width", "border-right-width", "border-bottom-width", "border-left-width", "bottom", "box-sizing",
	"caption-side", "clear", "clip", "color", "content", "counter-increment", "counter-reset", "cursor",
	"direction", "display", "empty-cells", "float", "font-family", "font-size", "font-size-adjust", "font-stretch",
	"font-style", "font-variant", "font-weight", "font-height", "height", "left", "letter-spacing", "line-height",
	"list-style-image", "list-style-position", "list-style-type", "margin-top", "margin-right", "margin-bottom",
	"margin-left", "marker-offset", "marquee-direction", "marquee-play-count", "marquee-speed", "marquee-style",
	"max-height", "max-width", "min-height", "min-width", "opacity", "outline-color", "outline-style", "outline-width", "outline-offset",
	"overflow-style", "overflow-x", "overflow-y", "padding-top", "padding-right","padding-bottom", "padding-left", "position", 
	"quotes", "right", "table-layout", "text-align", "text-decoration", "text-indent", "text-shadow", "text-transform",
	"top", "unicode-bidi", "vertical-align", "visibility", "white-space", "width", "word-spacing",
	"x-line-color", "x-marquee-increment", "x-max-margin-top", "x-max-margin-right", "x-max-margin-bottom", "x-max-margin-left",
	"x-max-padding-top", "x-max-padding-right", "x-max-padding-bottom", "x-max-padding-left", "x-table-rules", "x-text-state",
	"z-index", "wap-marquee-style", "wap-marquee-loop", "wap-marquee-dir", "wap-marquee-speed", "wap-accesskey",
	"wap-input-format", "wap-input-required", 
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
    "input-format",
#endif /* SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT */
#ifdef SLIM_CONFIG_CSS_EXTENSION_BROADCAST
	"used-key-list", "resolution", "resolution-width", "resolution-height",
#endif
	"SLIM_STYLE_NAME_ANON",
};

SLIM_ROM char * SLIM_ROM cSlim_Style_DebugStringOfEnum[SLIM_STYLE_ENUMS + 2] = {
	"100", "200", "300", "400", "500", "600", "700", "800", "900", "absolute", "alias", "all", "all-scroll", "armenian",
	"auto", "baseline", "bidi-override", "block", "bold", "bolder", "border-box", "both", "bottom", "capitalize",
	"cell", "center", "circle", "cjk-ideographic", "close-quote", "col-resize", "collapse", "cols", "compact",
	"condensed", "content-box", "context-menu", "copy", "crosshair", "dashed", "decimal", "decimal-leading-zero",
	"default", "disc", "dotted", "double", "e-resize", "embed", "ew-resize", "expanded", "extra-condensed",
	"extra-expanded", "fixed", "forward", "georgian", "groove", "groups", "hebrew", "help", "hidden", "hide",
	"hiragana", "hiragana-iroha", "inherit", "inline", "inline-block", "inline-table", "inset", "inside",
	"invert", "italic", "justify", "katakana", "katakana-iroha", "large", "larger", "left", "lighter", "list-item",
	"lower-alpha", "lower-greek", "lower-latin", "lower-roman", "lowercase", "ltr", "marker", "marquee-block", "marquee-line",
	"medium", "middle", "move", "n-resize", "narrower", "ne-resize", "nesw-resize", "no-close-quote", "no-drop",
	"no-open-quote", "no-repeat", "none", "normal", "not-allowed", "nowrap", "ns-resize", "nw-resize", "nwse-resize",
	"oblique", "open-quote", "outset", "outside", "pointer", "pre", "pre-line", "pre-wrap", "progress", "relative",
	"repeat", "repeat-x", "repeat-y", "reverse", "ridge", "right", "row-resize", "rows", "rtl", "run-in", "s-resize",
	"scroll", "se-resize", "semi-condensed", "semi-expanded", "separate", "show", "small", "small-caps", "smaller", "solid",
	"square", "static", "sub", "super", "sw-resize", "table", "table-caption", "table-cell", "table-column", "table-column-group",
	"table-footer-group", "table-header-group", "table-row", "table-row-group", "text", "text-bottom", "text-top",
	"thick", "thin", "top", "ultra-condensed", "ultra-expanded", "upper-alpha", "upper-latin", "upper-roman", "uppercase",
	"vertical-text", "visible", "w-resize", "wait", "wider", "x-large", "x-small", "xx-large", "xx-small", "-wap-marquee",
	"slide", "alternate", "infinite", "true", "false", "up", "down", "fast", "slow", "hand", "grab", "grabbing",
	"zoom-in", "zoom-out", "x-center", "x-larger", "x-left", "x-right", "x-smaller", "x-scroll", "x-slide",
	"basic", "data-button", "numeric-tuning", "other-tuning", "special-1", "special-2", "special-3", "special-4",
	"misc", "240x160", "240x320", "240x480", "240x640", "240x800", "960x540", "720x480", "160x120", "160x240",
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT
	"numeric","alpha-numeric", 
#endif /* SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT */
	"SLIM_STYLE_ENUM_ANON", "SLIM_STYLE_ENUM_UNDEFINED",
};
#endif

/* default scroll amount of MARQUEE. compatible to IE */
#define SLIM_STYLE_DEFAULT_MARQUEE_INCREMENT	6

SLIM_PRIVATE TElementStylePreference SLIM_ROM cSlim_Style_DefaultPreference = {
	SLIM_STYLE_ENUM_INLINE,		/* display */
	SLIM_STYLE_ENUM_NONE,		/* float */
	SLIM_STYLE_ENUM_STATIC,		/* position */
	{1000, 1000},				/* lineheight */
	SLIM_STYLE_ENUM_BASELINE,	/* vertical-align */
	SLIM_STYLE_ENUM_MIDDLE,		/* vertical-align (table) */
	SLIM_COLOR_TRANSPARENT,		/* background-color */
	SLIM_STYLE_ENUM_REPEAT,		/* background-repeat */
	SLIM_STYLE_ENUM_SCROLL,		/* background-attachment */
	SLIM_COLOR_BLACK,			/* color */
	SLIM_STYLE_ENUM_LEFT,		/* text-align */
	SLIM_STYLE_ENUM_NORMAL,		/* white-space */
	SLIM_COLOR_BLACK,			/* border-color */
	SLIM_STYLE_ENUM_NONE,		/* border-style */
	SLIM_STYLE_ENUM_SEPARATE,	/* border-collapse */
	SLIM_STYLE_ENUM_VISIBLE,	/* visibility */
	SLIM_STYLE_ENUM_TOP,		/* caption-side */
	SLIM_STYLE_ENUM_AUTO,		/* table-layout */
	SLIM_STYLE_ENUM_DISC,		/* list-style-type */
	slim_nil,                   /* font-family */
	SLIM_FONT_SIZE_MEDIUM,      /* font-size */
	{150, 100},					/* larger */
	{100, 150},					/* smaller */
	SLIM_STYLE_ENUM_LTR,		/* direction */
	1,							/* marquee-play-count */
	SLIM_STYLE_DEFAULT_MARQUEE_INCREMENT	/* marquee-increment */
};

/* util to determine side effect */

struct TStyleOutlineEffectInfo_ {
	TStyleTuple_Enum fOutlineStyle;
	TStyleTuple_Scalar fOutlineWidth;
	TStyleTuple_Scalar fOutlineOffset;
};
typedef struct TStyleOutlineEffectInfo_ TStyleOutlineEffectInfo;

struct TStyleEffectInfo_ {
	TEditorDimensionInfo fDimensionInfo;
	TStyleOutlineEffectInfo fOutlineEffectInfo;
	slim_int fPosition;
	slim_int fFlag;
};
typedef struct TStyleEffectInfo_ TStyleEffectInfo;

#define SLIM_STYLE_CHANGED_TOP				0x00000001
#define SLIM_STYLE_CHANGED_RIGHT			0x00000002
#define SLIM_STYLE_CHANGED_BOTTOM			0x00000004
#define SLIM_STYLE_CHANGED_LEFT				0x00000008
#define SLIM_STYLE_CHANGED_BORDER_STYLE		0x00000010
#define SLIM_STYLE_CHANGED_BORDER_WIDTH		0x00000020
#define SLIM_STYLE_CHANGED_OUTLINE_STYLE	0x00000100
#define SLIM_STYLE_CHANGED_OUTLINE_WIDTH	0x00000200
#define SLIM_STYLE_CHANGED_OUTLINE_OFFSET	0x00000400
#define SLIM_STYLE_CHANGED_TEXT_TRANSFORM	0x00000800

#define SLIM_STYLE_CHANGED_TRBL_MASK		(SLIM_STYLE_CHANGED_TOP|SLIM_STYLE_CHANGED_RIGHT|SLIM_STYLE_CHANGED_BOTTOM|SLIM_STYLE_CHANGED_LEFT)

void
TEditorDimensionInfo_Tidy(TEditorDimensionInfo *self, slim_fixed_point in_mag)
{
	slim_int i, border_width;

	border_width = slim_www_adjust_coord2(4, SLIM_FIXED_POINT_NUMER(in_mag), SLIM_FIXED_POINT_DENOM(in_mag));	/* Ugh!: config */

	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		self->fMargin[i].fName = (slim_byte)(SLIM_STYLE_NAME_MARGIN_TOP + i);
		self->fMargin[i].fType = SLIM_STYLE_TUPLE_INTEGER;
		self->fMargin[i].fFlag = SLIM_FLAG_NONE;
		self->fMargin[i].fEnum = SLIM_STYLE_ENUM_ANON;
		self->fMargin[i].u.Integer = 0;
		self->fBorderWidth[i].fName = (slim_byte)(SLIM_STYLE_NAME_BORDER_TOP_WIDTH + i);
		self->fBorderWidth[i].fType = SLIM_STYLE_TUPLE_INTEGER;
		self->fBorderWidth[i].fFlag = SLIM_FLAG_NONE;
		self->fBorderWidth[i].fEnum = SLIM_STYLE_ENUM_ANON;
		self->fBorderWidth[i].u.Integer = border_width;
		self->fBorderStyle[i].fName = (slim_byte)(SLIM_STYLE_NAME_BORDER_TOP_STYLE + i);
		self->fBorderStyle[i].fType = SLIM_STYLE_TUPLE_ENUM;
		self->fBorderStyle[i].fEnum = SLIM_STYLE_ENUM_NONE;
		self->fBorderStyle[i].fFlag = SLIM_FLAG_NONE;
		self->fPadding[i].fName = (slim_byte)(SLIM_STYLE_NAME_PADDING_TOP + i);
		self->fPadding[i].fType = SLIM_STYLE_TUPLE_INTEGER;
		self->fPadding[i].fFlag = SLIM_FLAG_NONE;
		self->fPadding[i].fEnum = SLIM_STYLE_ENUM_ANON;
		self->fPadding[i].u.Integer = 0;
	}
	self->fWidth.fName = SLIM_STYLE_NAME_WIDTH;
	self->fWidth.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fWidth.fFlag = SLIM_FLAG_NONE;
	self->fWidth.fEnum = SLIM_STYLE_ENUM_AUTO;
	self->fHeight.fName = SLIM_STYLE_NAME_HEIGHT;
	self->fHeight.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fHeight.fFlag = SLIM_FLAG_NONE;
	self->fHeight.fEnum = SLIM_STYLE_ENUM_AUTO;

	/* SLIM_STYLE_NAME_{TOP,LEFT,RIGHT,BOTTOM} aren't consecutive */
	self->fLeft.fName = SLIM_STYLE_NAME_LEFT;
	self->fLeft.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fLeft.fFlag = SLIM_FLAG_NONE;
	self->fLeft.fEnum = SLIM_STYLE_ENUM_AUTO;
	self->fTop.fName = SLIM_STYLE_NAME_TOP;
	self->fTop.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fTop.fFlag = SLIM_FLAG_NONE;
	self->fTop.fEnum = SLIM_STYLE_ENUM_AUTO;
	self->fBottom.fName = SLIM_STYLE_NAME_BOTTOM;
	self->fBottom.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fBottom.fFlag = SLIM_FLAG_NONE;
	self->fBottom.fEnum = SLIM_STYLE_ENUM_AUTO;
	self->fRight.fName = SLIM_STYLE_NAME_RIGHT;
	self->fRight.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fRight.fFlag = SLIM_FLAG_NONE;
	self->fRight.fEnum = SLIM_STYLE_ENUM_AUTO;

	self->fMaxWidth.fName = SLIM_STYLE_NAME_MAX_WIDTH;
	self->fMaxWidth.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fMaxWidth.fFlag = SLIM_FLAG_NONE;
	self->fMaxWidth.fEnum = SLIM_STYLE_ENUM_NONE;
	self->fMinWidth.fName = SLIM_STYLE_NAME_MIN_WIDTH;
	self->fMinWidth.fType = SLIM_STYLE_TUPLE_INTEGER;
	self->fMinWidth.fFlag = SLIM_FLAG_NONE;
	self->fMinWidth.fEnum = SLIM_STYLE_ENUM_ANON;
	self->fMinWidth.u.Integer = 0;
	self->fMaxHeight.fName = SLIM_STYLE_NAME_MAX_HEIGHT;
	self->fMaxHeight.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fMaxHeight.fFlag = SLIM_FLAG_NONE;
	self->fMaxHeight.fEnum = SLIM_STYLE_ENUM_NONE;
	self->fMinHeight.fName = SLIM_STYLE_NAME_MIN_HEIGHT;
	self->fMinHeight.fType = SLIM_STYLE_TUPLE_INTEGER;
	self->fMinHeight.fFlag = SLIM_FLAG_NONE;
	self->fMinHeight.fEnum = SLIM_STYLE_ENUM_ANON;
	self->fMinHeight.u.Integer = 0;
}

void
TEditorDimensionInfo_ImportFromTuple(TEditorDimensionInfo *self, TStyleTuple *in_tuple)
{
	switch (in_tuple->uObject.fName) {
	case SLIM_STYLE_NAME_WIDTH:
		self->fWidth = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_HEIGHT:
		self->fHeight = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_LEFT:
		self->fLeft = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_TOP:
		self->fTop = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_RIGHT:
		self->fRight = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_BOTTOM:
		self->fBottom = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_MARGIN_LEFT:
	case SLIM_STYLE_NAME_MARGIN_TOP:
	case SLIM_STYLE_NAME_MARGIN_RIGHT:
	case SLIM_STYLE_NAME_MARGIN_BOTTOM:
		self->fMargin[in_tuple->uObject.fName - SLIM_STYLE_NAME_MARGIN_TOP] = in_tuple->uScalar;
		break;
	case SLIM_STYLE_NAME_BORDER_LEFT_WIDTH:
	case SLIM_STYLE_NAME_BORDER_TOP_WIDTH:
	case SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH:
	case SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH:
		self->fBorderWidth[in_tuple->uObject.fName - SLIM_STYLE_NAME_BORDER_TOP_WIDTH] = in_tuple->uScalar;
		break;
	case SLIM_STYLE_NAME_BORDER_LEFT_STYLE:
	case SLIM_STYLE_NAME_BORDER_TOP_STYLE:
	case SLIM_STYLE_NAME_BORDER_RIGHT_STYLE:
	case SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE:
		self->fBorderStyle[in_tuple->uObject.fName - SLIM_STYLE_NAME_BORDER_TOP_STYLE] = in_tuple->uEnum;
		break;
	case SLIM_STYLE_NAME_PADDING_LEFT:
	case SLIM_STYLE_NAME_PADDING_TOP:
	case SLIM_STYLE_NAME_PADDING_RIGHT:
	case SLIM_STYLE_NAME_PADDING_BOTTOM:
		self->fPadding[in_tuple->uObject.fName - SLIM_STYLE_NAME_PADDING_TOP] = in_tuple->uScalar;
		break;
	case SLIM_STYLE_NAME_MAX_WIDTH:
		self->fMaxWidth = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_MAX_HEIGHT:
		self->fMaxHeight = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_MIN_WIDTH:
		self->fMinWidth = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_MIN_HEIGHT:
		self->fMinHeight = in_tuple->uScalar; break;
	default:
		break;
	}
}

void
TEditorDimensionInfo_InitByTuple(TEditorDimensionInfo *self, slim_byte *in_tuple, slim_fixed_point in_mag)
{
	TStyleTuple *tuple;

	TEditorDimensionInfo_Tidy(self, in_mag);
	while (in_tuple) {
		tuple = (TStyleTuple *)in_tuple;
		if (tuple->uObject.fType == SLIM_STYLE_TUPLE_EOL)
			break;
		TEditorDimensionInfo_ImportFromTuple(self, tuple);
		in_tuple += cSlim_Style_TupleSizeTable[tuple->uObject.fType];
	}
}

static void
TStyleOutlineEffectInfo_Tidy(TStyleOutlineEffectInfo *self)
{
	self->fOutlineStyle.fName = SLIM_STYLE_NAME_OUTLINE_STYLE;
	self->fOutlineStyle.fType = SLIM_STYLE_TUPLE_ENUM;
	self->fOutlineStyle.fEnum = SLIM_STYLE_ENUM_NONE;
	self->fOutlineStyle.fFlag = SLIM_FLAG_NONE;
	self->fOutlineWidth.fName = SLIM_STYLE_NAME_OUTLINE_WIDTH;
	self->fOutlineWidth.fType = SLIM_STYLE_TUPLE_INTEGER;
	self->fOutlineWidth.fFlag = SLIM_FLAG_NONE;
	self->fOutlineWidth.fEnum = SLIM_STYLE_ENUM_ANON;
	self->fOutlineWidth.u.Integer = 0;
	self->fOutlineOffset.fName = SLIM_STYLE_NAME_OUTLINE_OFFSET;
	self->fOutlineOffset.fType = SLIM_STYLE_TUPLE_INTEGER;
	self->fOutlineOffset.fFlag = SLIM_FLAG_NONE;
	self->fOutlineOffset.fEnum = SLIM_STYLE_ENUM_ANON;
	self->fOutlineOffset.u.Integer = 0;
}

static void
TStyleOutlineEffectInfo_ImportFromTuple(TStyleOutlineEffectInfo *self, TStyleTuple *in_tuple)
{
	switch (in_tuple->uObject.fName) {
	case SLIM_STYLE_NAME_OUTLINE_STYLE:
		self->fOutlineStyle = in_tuple->uEnum; break;
	case SLIM_STYLE_NAME_OUTLINE_WIDTH:
		self->fOutlineWidth = in_tuple->uScalar; break;
	case SLIM_STYLE_NAME_OUTLINE_OFFSET:
		self->fOutlineOffset = in_tuple->uScalar; break;
	default:
		break;
	}
}

static void
TStyleEffectInfo_SetChangedFlag(TStyleEffectInfo *self, TStyleTuple_Object *in_tuple)
{
	switch (in_tuple->fName) {
	case SLIM_STYLE_NAME_LEFT:
		self->fFlag |= SLIM_STYLE_CHANGED_LEFT; break;
	case SLIM_STYLE_NAME_RIGHT:
		self->fFlag |= SLIM_STYLE_CHANGED_RIGHT; break;
	case SLIM_STYLE_NAME_TOP:
		self->fFlag |= SLIM_STYLE_CHANGED_TOP; break;
	case SLIM_STYLE_NAME_BOTTOM:
		self->fFlag |= SLIM_STYLE_CHANGED_BOTTOM; break;
	case SLIM_STYLE_NAME_BORDER_LEFT_STYLE:
	case SLIM_STYLE_NAME_BORDER_RIGHT_STYLE:
	case SLIM_STYLE_NAME_BORDER_TOP_STYLE:
	case SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE:
		self->fFlag |= SLIM_STYLE_CHANGED_BORDER_STYLE; break;
	case SLIM_STYLE_NAME_BORDER_LEFT_WIDTH:
	case SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH:
	case SLIM_STYLE_NAME_BORDER_TOP_WIDTH:
	case SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH:
		self->fFlag |= SLIM_STYLE_CHANGED_BORDER_WIDTH; break;
	case SLIM_STYLE_NAME_OUTLINE_STYLE:
		self->fFlag |= SLIM_STYLE_CHANGED_OUTLINE_STYLE; break;
	case SLIM_STYLE_NAME_OUTLINE_WIDTH:
		self->fFlag |= SLIM_STYLE_CHANGED_OUTLINE_WIDTH; break;
	case SLIM_STYLE_NAME_OUTLINE_OFFSET:
		self->fFlag |= SLIM_STYLE_CHANGED_OUTLINE_OFFSET; break;
	case SLIM_STYLE_NAME_TEXT_TRANSFORM:
		self->fFlag |= SLIM_STYLE_CHANGED_TEXT_TRANSFORM; break;
	default:
		break;
	}
}

static slim_int
TStyleEffectInfo_DetermineEffect(TStyleEffectInfo *self, TStyleEffectInfo *in_info,
								 slim_bool in_replaced, TElementStyleClass *in_class, slim_int *out_effect_flag)
{
	TEditorDimensionInfo *info1, *info2;
	TStyleOutlineEffectInfo *outline_info1, *outline_info2;
	slim_int flag, effect, i;
	slim_bool hidden_border;

	info1 = &self->fDimensionInfo;
	info2 = &in_info->fDimensionInfo;
	outline_info1 = &self->fOutlineEffectInfo;
	outline_info2 = &in_info->fOutlineEffectInfo;
	flag = (self->fFlag | in_info->fFlag);
	effect = SLIM_STYLE_EFFECT_REDRAW;

	/* check BORDER-STYLE/BORDER-WIDTH */
	if (flag & (SLIM_STYLE_CHANGED_BORDER_STYLE|SLIM_STYLE_CHANGED_BORDER_WIDTH)) {
		for (i = 0; i < SLIM_STYLE_EDGES; i++) {
			if (info1->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_INHERIT
					&& info2->fBorderStyle[i].fEnum != SLIM_STYLE_ENUM_INHERIT)
				return SLIM_STYLE_EFFECT_REFORMAT;
			if (info1->fBorderStyle[i].fEnum != SLIM_STYLE_ENUM_INHERIT
					&& info2->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_INHERIT)
				return SLIM_STYLE_EFFECT_REFORMAT;
			hidden_border = slim_false;
			if (info1->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_NONE
					|| info1->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_HIDDEN) {
				info1->fBorderWidth[i].fEnum = SLIM_STYLE_ENUM_ANON;
				info1->fBorderWidth[i].fType = SLIM_STYLE_TUPLE_INTEGER;
				info1->fBorderWidth[i].u.Integer = 0;
				hidden_border = slim_true;
			}
			if (info2->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_NONE
					|| info2->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_HIDDEN) {
				info2->fBorderWidth[i].fEnum = SLIM_STYLE_ENUM_ANON;
				info2->fBorderWidth[i].fType = SLIM_STYLE_TUPLE_INTEGER;
				info2->fBorderWidth[i].u.Integer = 0;
				hidden_border = slim_true;
			}
			if (info1->fBorderWidth[i].fEnum == SLIM_STYLE_ENUM_INHERIT
					&& info2->fBorderWidth[i].fEnum != SLIM_STYLE_ENUM_INHERIT)
				return SLIM_STYLE_EFFECT_REFORMAT;
			if (info1->fBorderWidth[i].fEnum != SLIM_STYLE_ENUM_INHERIT
					&& info2->fBorderWidth[i].fEnum == SLIM_STYLE_ENUM_INHERIT)
				return SLIM_STYLE_EFFECT_REFORMAT;
			if (hidden_border || (flag & SLIM_STYLE_CHANGED_BORDER_WIDTH)) {
				if (!ElementStyle_CheckStyleEquality(in_class, (TStyleTuple *)&info1->fBorderWidth[i], (TStyleTuple *)&info2->fBorderWidth[i]))
					return SLIM_STYLE_EFFECT_REFORMAT;
			} else {
				SLIM_ASSERT(ElementStyle_CheckStyleEquality(in_class, (TStyleTuple *)&info1->fBorderWidth[i], (TStyleTuple *)&info2->fBorderWidth[i]));
			}
		}
	}

	SLIM_ASSERT(self->fPosition == in_info->fPosition);
	switch (self->fPosition) {
	case SLIM_STYLE_ENUM_STATIC:
		break;
	case SLIM_STYLE_ENUM_RELATIVE:
		if (flag & SLIM_STYLE_CHANGED_TRBL_MASK)
			effect = SLIM_STYLE_EFFECT_REPOSITION;
		break;
	case SLIM_STYLE_ENUM_ABSOLUTE:
	case SLIM_STYLE_ENUM_FIXED:
	case SLIM_STYLE_ENUM_INHERIT:
	default:
		/* check LEFT/WIDTH/RIGHT */
		if ((flag & (SLIM_STYLE_CHANGED_LEFT|SLIM_STYLE_CHANGED_RIGHT)) == (SLIM_STYLE_CHANGED_LEFT|SLIM_STYLE_CHANGED_RIGHT))
			return SLIM_STYLE_EFFECT_REFORMAT;
		SLIM_ASSERT(ElementStyle_CheckStyleEquality(in_class, (TStyleTuple *)&info1->fWidth, (TStyleTuple *)&info2->fWidth));
		if (flag & (SLIM_STYLE_CHANGED_LEFT|SLIM_STYLE_CHANGED_RIGHT)) {
			if ((info1->fWidth.fEnum == SLIM_STYLE_ENUM_AUTO || info1->fWidth.fEnum == SLIM_STYLE_ENUM_INHERIT)
				&& !in_replaced)
				return SLIM_STYLE_EFFECT_REFORMAT;
			effect = SLIM_STYLE_EFFECT_REPOSITION;
		}
		/* check TOP/HEIGHT/BOTTOM */
		if ((flag & (SLIM_STYLE_CHANGED_TOP|SLIM_STYLE_CHANGED_BOTTOM)) == (SLIM_STYLE_CHANGED_TOP|SLIM_STYLE_CHANGED_BOTTOM))
			return SLIM_STYLE_EFFECT_REFORMAT;
		SLIM_ASSERT(ElementStyle_CheckStyleEquality(in_class, (TStyleTuple *)&info1->fHeight, (TStyleTuple *)&info2->fHeight));
		if (flag & (SLIM_STYLE_CHANGED_TOP|SLIM_STYLE_CHANGED_BOTTOM)) {
			if ((info1->fHeight.fEnum == SLIM_STYLE_ENUM_AUTO || info1->fHeight.fEnum == SLIM_STYLE_ENUM_INHERIT)
				&& !in_replaced)
				return SLIM_STYLE_EFFECT_REFORMAT;
			effect = SLIM_STYLE_EFFECT_REPOSITION;
		}
		break;
	}

	/* check OUTLINE-STYLE */
	if (flag & SLIM_STYLE_CHANGED_OUTLINE_STYLE) {
		if (outline_info1->fOutlineStyle.fEnum == SLIM_STYLE_ENUM_NONE &&
			outline_info2->fOutlineStyle.fEnum != SLIM_STYLE_ENUM_NONE) {
			*out_effect_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT;
		} else if (outline_info1->fOutlineStyle.fEnum != SLIM_STYLE_ENUM_NONE &&
				   outline_info2->fOutlineStyle.fEnum == SLIM_STYLE_ENUM_NONE) {
			*out_effect_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT;
		} else {
			*out_effect_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REDRAW;
		}
	}
	/* check OUTLINE-WIDTH/OUTLINE-OFFSET */
	if (flag & (SLIM_STYLE_CHANGED_OUTLINE_WIDTH|SLIM_STYLE_CHANGED_OUTLINE_OFFSET)) {
		*out_effect_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_RESIZE;
		if (!(*out_effect_flag & SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT)) {
			slim_int outline_ext1, outline_ext2;
			SLIM_ASSERT(outline_info1->fOutlineWidth.fType == SLIM_STYLE_TUPLE_INTEGER);
			SLIM_ASSERT(outline_info1->fOutlineOffset.fType == SLIM_STYLE_TUPLE_INTEGER);
			SLIM_ASSERT(outline_info2->fOutlineWidth.fType == SLIM_STYLE_TUPLE_INTEGER);
			SLIM_ASSERT(outline_info2->fOutlineOffset.fType == SLIM_STYLE_TUPLE_INTEGER);
			outline_ext1 = outline_info1->fOutlineWidth.u.Integer + outline_info1->fOutlineOffset.u.Integer;
			outline_ext2 = outline_info2->fOutlineWidth.u.Integer + outline_info2->fOutlineOffset.u.Integer;
			if (outline_ext1 != outline_ext2)
				*out_effect_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REFORMAT;
			else
				*out_effect_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REDRAW;
		}
	}
	return effect;
}

/* hash */
static slim_opaque
ElementStyle_GetHashKey(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static slim_int
ElementStyle_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	return ((TElementStyleTuple*)in_item_key)->fHash;
}

static slim_int
ElementStyle_ExtHash(slim_opaque in_ext_key)
{
	return ((TElementStyleTuple*)in_ext_key)->fHash;
}

static slim_bool
ElementStyle_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TElementStyleTuple *item, *ext;
	item = (TElementStyleTuple*)in_item_key;
	ext = (TElementStyleTuple*)in_ext_key;

	return ((item->fPageFont == ext->fPageFont) && (item->fExistenceFlag == ext->fExistenceFlag) &&
			(item->fHash == ext->fHash) && (slim_memcmp(&item->fTuple, &ext->fTuple, item->fLen)==0));
}

static void *
ElementStyle_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TElementStyleVarBag_LocateItem((TElementStyleVarBag*)in_item_coll, (slim_pix)in_item);
}

static void
ElementStyle_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TElementStyleVarBag_UnlocateItem((TElementStyleVarBag*)in_item_coll, (slim_pix)in_item);
}

static slim_bool
ElementStyle_ShareStyleTuple(TElementStyleClass *in_class, TElementStyle *in_style, TElementStyleTuple *in_style_tuple,
							 slim_pix in_page_font)
{
	TElementStyleVarBag *varbag = &in_class->fVarBag;
	THash *hash = &in_class->fHash;
	TElementStyleTuple page_font_only_style, *style_tuple;
	slim_int full_hash;
	slim_pix pix;
	
	/* check hash */
	if (in_style_tuple == slim_nil) {
		TStyleTuple_Object *tuple;
		in_style_tuple = &page_font_only_style;
		in_style_tuple->fExistenceFlag = SLIM_FLAG_NONE;
		in_style_tuple->fLen = cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_EOL];
		tuple = (TStyleTuple_Object *)&in_style_tuple->fTuple;
		tuple->fEnum = tuple->fFlag = 0;
		tuple->fName = 255;	/* for safety */
		tuple->fType = SLIM_STYLE_TUPLE_EOL;
	}
	in_style_tuple->fPageFont = in_page_font;
	in_style_tuple->fHash = slim_ss_hash((slim_char*)in_style_tuple->fTuple, in_style_tuple->fLen);
	pix = (slim_pix)THash_Find1(hash, (slim_opaque)in_style_tuple, &full_hash);
	if (pix) {
		/* same style is found, share it */
		style_tuple = TElementStyleVarBag_LocateItem(varbag, pix);
		style_tuple->fUseCount++;
		TElementStyleVarBag_UnlocateItem(varbag, pix);
	} else {
		/* this is new style, replace and add to hash */
		pix = TElementStyleVarBag_NewItem(varbag, TElementStyleTuple_Size(in_style_tuple));
		if (pix == slim_pix_nil)
			return slim_false;
		style_tuple = TElementStyleVarBag_LocateItem(varbag, pix);
		slim_memcpy(style_tuple, in_style_tuple, TElementStyleTuple_Size(in_style_tuple));
		style_tuple->fUseCount = 1;
		THash_Insert1(hash, (slim_opaque)pix, style_tuple, full_hash);
		TElementStyleVarBag_UnlocateItem(varbag, pix);
	}
	TElementStyle_Tidy(in_style, in_class);
	in_style->fPix = pix;
	return slim_true;
}

/* function */

void *
ElementStyle_Init_FindTuple(TElementStyleInitializer *in_init, slim_int in_name)
{
	slim_byte *p, *endp;
	TStyleTuple_Object *tuple;

	if (!(in_init->fNewStyleTuple->fExistenceFlag & SLIM_STYLE_TUPLENAMEHASH(in_name)))
		return slim_nil;
	p = (slim_byte*)in_init->fNewStyleTuple->fTuple; endp = p + in_init->fNewStyleTuple->fLen;
	while (p < endp){
		tuple = (TStyleTuple_Object *)p;
		if (tuple->fName == in_name)
			return tuple;
		p += cSlim_Style_TupleSizeTable[tuple->fType];
	}
	return slim_nil;
}

/* locate safe */
static void *
ElementStyle_Init_AllocTuple(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_type, slim_int in_flag,
	slim_int in_enum)
{
	TStyleTuple_Object *tuple;

	tuple = ElementStyle_Init_FindTuple(in_init, in_name);
	SLIM_ASSERT(SLIM_IF_THEN(tuple,
		cSlim_Style_TupleSizeTable[tuple->fType] == cSlim_Style_TupleSizeTable[in_type]));
	if (tuple == slim_nil){
		if (TElementStyleTuple_Size(in_init->fNewStyleTuple) + cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_EOL] +
			cSlim_Style_TupleSizeTable[in_type] <= SLIM_CONFIG_ELEMENT_STYLE_TUPLE_SIZE) {
			tuple = (TStyleTuple_Object *)((slim_byte*)in_init->fNewStyleTuple->fTuple + in_init->fNewStyleTuple->fLen);
			in_init->fNewStyleTuple->fExistenceFlag |= SLIM_STYLE_TUPLENAMEHASH(in_name);
			in_init->fNewStyleTuple->fLen += cSlim_Style_TupleSizeTable[in_type];
		} else {
			return slim_nil;
		}
	}else if (tuple->fFlag & SLIM_STYLE_READONLY){
		return slim_nil;
	}
	SLIM_ASSERT_TYPE(tuple->fName, slim_byte);
	SLIM_ASSERT_TYPE(tuple->fType, slim_byte);
	SLIM_ASSERT_TYPE(tuple->fFlag, slim_byte);
	SLIM_ASSERT_TYPE(tuple->fEnum, slim_byte);
	tuple->fName = (slim_byte)in_name;
	tuple->fType = (slim_byte)in_type;
	tuple->fFlag = (slim_byte)((in_flag & ~SLIM_STYLE_TYPEMASK) | in_init->fStyleType);
	tuple->fEnum = (slim_byte)in_enum;
	if (SLIM_STYLE_ISFONTPROPERTY(in_name))
		in_init->fFlag |= SLIM_STYLE_FONTSPECIFIED;
	return tuple;
}

static void
ElementStyle_Init_AddEOL(TElementStyleInitializer *in_init)
{
	TStyleTuple_Object *tuple;

	tuple = (TStyleTuple_Object *)((slim_byte*)in_init->fNewStyleTuple->fTuple + in_init->fNewStyleTuple->fLen);
	tuple->fEnum = tuple->fFlag = 0;
	tuple->fName = 255;	/* for safety */
	tuple->fType = SLIM_STYLE_TUPLE_EOL;
	in_init->fNewStyleTuple->fLen += cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_EOL];
}

static void
ElementStyle_Init_InheritX(TElementStyleInitializer *in_init, TStyleTuple_Object *in_parent_tuple)
{
	slim_int bytes;
	TStyleTuple_Object *tuple;

	bytes = cSlim_Style_TupleSizeTable[in_parent_tuple->fType];
	tuple = ElementStyle_Init_FindTuple(in_init, in_parent_tuple->fName);
	if (tuple == slim_nil){
		tuple = (TStyleTuple_Object *)((slim_byte*)in_init->fNewStyleTuple->fTuple + in_init->fNewStyleTuple->fLen);
		in_init->fNewStyleTuple->fExistenceFlag |= SLIM_STYLE_TUPLENAMEHASH(in_parent_tuple->fName);
		in_init->fNewStyleTuple->fLen += bytes;
	}else if (tuple->fFlag & SLIM_STYLE_READONLY){
		return;
	}
	slim_memcpy(tuple, in_parent_tuple, bytes);
	tuple->fFlag = (slim_byte)(tuple->fFlag | SLIM_STYLE_INHERITED);	SLIM_ASSERT_TYPE(tuple->fFlag, slim_byte);
	tuple->fFlag = (slim_byte)(tuple->fFlag & ~SLIM_STYLE_READONLY);	SLIM_ASSERT_TYPE(tuple->fFlag, slim_byte);
	/* Style origin in tuple->fFlag is same as parent's one.*/
}

/* API */
void
TElementStylePreference_Initialize(TElementStylePreference *self)
{
	*self = cSlim_Style_DefaultPreference;
}

slim_bool
ElementStyle_Initialize(TElementStyleClass *in_class, TCSSParser *in_css_parser, TElementStylePreference *in_stylepref)
{
	slim_bool result;
	in_class->fCSSParser = in_css_parser; /* to reffer CSS default value */
	if(in_stylepref)
		in_class->fPreference = in_stylepref;
	else
		in_class->fPreference = (TElementStylePreference *)&cSlim_Style_DefaultPreference;
	in_class->fGetInitialStyleProc = slim_nil;
	SLIM_FROM_PUSH(SLIM_LAYOUT_FROM_ELEMENT_STYLE);
	result = TElementStyleVarBag_Initialize(&in_class->fVarBag);
	in_class->fFlag = 0;
	SLIM_FROM_POP();
	THash_Initialize(&in_class->fHash, SLIM_CONFIG_ELEMENT_STYLE_HASH_SIZE, SLIM_OFFSETOF(TElementStyleTuple, fHashNext),
					 (slim_opaque)&in_class->fVarBag, (slim_opaque)&in_class->fVarBag, ElementStyle_GetHashKey,
					 ElementStyle_ItemHash, ElementStyle_ExtHash, ElementStyle_HashEqual,
					 ElementStyle_HashLock, ElementStyle_HashUnlock, &in_class->fHashTable[0]);
	return result;
}

void
ElementStyle_Finalize(TElementStyleClass *in_class)
{
	THash_Finalize(&in_class->fHash);
	TElementStyleVarBag_Finalize(&in_class->fVarBag);
}

slim_bool
ElementStyle_GetInitialStyle_Default(TElementStyleClass *in_class, slim_int in_style_name, TStyleTuple *out_tuple)
{
	if (cSlim_StyleInfo[in_style_name].fInfoFlag & SLIM_STYLEINFO_NONTRIVIAL_INITVAL)
		return slim_false;		/* Ugh!: check other tuple */

	if (cSlim_StyleInfo[in_style_name].fInitialTupleEnum == SLIM_STYLE_ENUM_ANON) {
		switch (cSlim_StyleInfo[in_style_name].fInitialTupleType) {
		case SLIM_STYLE_TUPLE_INTEGER:
			if (in_style_name == SLIM_STYLE_NAME_FONT_SIZE) {
				out_tuple->uScalar.u.Integer = in_class->fPreference->fFontSize;
			} else if (in_style_name == SLIM_STYLE_NAME_MARQUEE_PLAY_COUNT ||
					   in_style_name == SLIM_STYLE_NAME_WAP_MARQUEE_LOOP) {
				out_tuple->uScalar.u.Integer = 1;
			} else if (in_style_name == SLIM_STYLE_NAME_OUTLINE_WIDTH) {
				out_tuple->uScalar.u.Integer = in_class->fCSSParser->fConvertValue.fMedium;
			} else if (in_style_name == SLIM_STYLE_NAME_X_MARQUEE_INCREMENT) {
				out_tuple->uScalar.u.Integer = in_class->fPreference->fMarqueeIncrement;
			} else {
				SLIM_ASSERT(in_style_name == SLIM_STYLE_NAME_MARGIN_TOP || in_style_name == SLIM_STYLE_NAME_MARGIN_RIGHT ||
							in_style_name == SLIM_STYLE_NAME_MARGIN_BOTTOM || in_style_name == SLIM_STYLE_NAME_MARGIN_LEFT ||
							in_style_name == SLIM_STYLE_NAME_MIN_HEIGHT || in_style_name == SLIM_STYLE_NAME_MIN_WIDTH ||
							in_style_name == SLIM_STYLE_NAME_PADDING_TOP || in_style_name == SLIM_STYLE_NAME_PADDING_RIGHT ||
							in_style_name == SLIM_STYLE_NAME_PADDING_BOTTOM || in_style_name == SLIM_STYLE_NAME_PADDING_LEFT ||
							in_style_name == SLIM_STYLE_NAME_TEXT_INDENT ||  in_style_name == SLIM_STYLE_NAME_OUTLINE_OFFSET ||
							in_style_name == SLIM_STYLE_NAME_X_MAX_MARGIN_TOP || in_style_name == SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT ||
							in_style_name == SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM || in_style_name == SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT ||
							in_style_name == SLIM_STYLE_NAME_X_MAX_PADDING_TOP || in_style_name == SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT ||
							in_style_name == SLIM_STYLE_NAME_X_MAX_PADDING_BOTTOM || in_style_name == SLIM_STYLE_NAME_X_MAX_PADDING_LEFT);
				out_tuple->uScalar.u.Integer = 0;
			}
			break;
		case SLIM_STYLE_TUPLE_FLOAT:
			SLIM_ASSERT(in_style_name == SLIM_STYLE_NAME_OPACITY);
			out_tuple->uScalar.u.Float = SLIM_DECIMAL_FIXED_POINT(1, 1);
			break;
		case SLIM_STYLE_TUPLE_BITFLAG:
			SLIM_ASSERT(in_style_name == SLIM_STYLE_NAME_TEXT_DECORATION || in_style_name == SLIM_STYLE_NAME_X_TEXT_STATE);
			out_tuple->uScalar.u.BitFlag = SLIM_FLAG_NONE;
			break;
		case SLIM_STYLE_TUPLE_COLOR:
			if (in_style_name == SLIM_STYLE_NAME_COLOR) {
				out_tuple->uScalar.u.Color = in_class->fPreference->fColor;
			} else {
				SLIM_ASSERT(in_style_name == SLIM_STYLE_NAME_BACKGROUND_COLOR);
				out_tuple->uScalar.u.Color = in_class->fPreference->fBackGroundColor;
			}
			break;
		case SLIM_STYLE_TUPLE_STRING:
			if (in_style_name == SLIM_STYLE_NAME_FONT_FAMILY) {
				out_tuple->uPointer.u.String = in_class->fPreference->fFontFamily;
			} else {
				SLIM_ASSERT(in_style_name == SLIM_STYLE_NAME_CONTENT || in_style_name == SLIM_STYLE_NAME_WAP_INPUT_FORMAT);
				out_tuple->uPointer.u.String = slim_nil;
			}
			break;
		case SLIM_STYLE_TUPLE_SCALARPAIR:
			SLIM_ASSERT(in_style_name == SLIM_STYLE_NAME_BACKGROUND_POSITION);
			out_tuple->uScalarPair.fFlagX = out_tuple->uScalarPair.fFlagY = SLIM_STYLE_UNIT_PERCENT|SLIM_STYLE_SCALARPAIR_FLOAT;
			out_tuple->uScalarPair.fX.uFloat = out_tuple->uScalarPair.fY.uFloat = 0;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}
	out_tuple->uObject.fName = (slim_byte)in_style_name;
	out_tuple->uObject.fType = cSlim_StyleInfo[in_style_name].fInitialTupleType;
	out_tuple->uObject.fFlag = cSlim_StyleInfo[in_style_name].fInitialTupleFlag;
	out_tuple->uObject.fEnum = cSlim_StyleInfo[in_style_name].fInitialTupleEnum;
	return slim_true;
}

slim_bool
ElementStyle_GetInitialStyle(TElementStyleClass *in_class, slim_int in_style_name, TStyleTuple *out_tuple)
{
	if (in_class->fGetInitialStyleProc)
		return (*in_class->fGetInitialStyleProc)(in_class, in_style_name, out_tuple);
	else
		return ElementStyle_GetInitialStyle_Default(in_class, in_style_name, out_tuple);
}

slim_bool
ElementStyle_CheckStyleEquality(TElementStyleClass *in_class, TStyleTuple *in_tuple1, TStyleTuple *in_tuple2)
{
	slim_byte *tuple1, *tuple2;
	slim_int len, flag1, flag2;

	SLIM_ASSERT(in_tuple1->uObject.fName == in_tuple2->uObject.fName);

	if (in_tuple1->uObject.fType != in_tuple2->uObject.fType ||
		in_tuple1->uObject.fEnum != in_tuple2->uObject.fEnum)
		return slim_false;

	tuple1 = (slim_byte *)in_tuple1; tuple2 = (slim_byte *)in_tuple2;
	len = cSlim_Style_TupleSizeTable[in_tuple1->uObject.fType] - sizeof(TStyleTuple_Object);
	/* Ugh!: memcmp should not be used for TFixedString or TURLString */
	if (len > 0 && slim_memcmp(tuple1 + sizeof(TStyleTuple_Object), tuple2 + sizeof(TStyleTuple_Object), len) != 0)
		return slim_false;

	flag1 = in_tuple1->uObject.fFlag;
	flag2 = in_tuple2->uObject.fFlag;
	if (flag1 != flag2) {
		slim_int type = in_tuple1->uObject.fType;

		if (type == SLIM_STYLE_TUPLE_COLOR) {
			slim_int ctype1 = flag1 & SLIM_STYLE_COLORMASK;
			slim_int ctype2 = flag2 & SLIM_STYLE_COLORMASK;
			if (ctype1 != ctype2) {
				if (ctype1 == SLIM_STYLE_COLOR_HTML ||
					ctype1 == SLIM_STYLE_COLOR_SYSTEM ||
					ctype2 == SLIM_STYLE_COLOR_HTML ||
					ctype2 == SLIM_STYLE_COLOR_SYSTEM)
					return slim_false;
			}
		} else {
			if ((flag1 & SLIM_STYLE_UNITMASK) != (flag2 & SLIM_STYLE_UNITMASK)) {
				switch (type) {
				case SLIM_STYLE_TUPLE_INTEGER:
					if (in_tuple1->uScalar.u.Integer != 0)
						return slim_false;
					break;
				case SLIM_STYLE_TUPLE_FLOAT:
					if (in_tuple1->uScalar.u.Float != 0)
						return slim_false;
					break;
				default:
					return slim_false;
				}
			}
		}
		if ((flag1 & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_REPLACEINIT) {
			if ((flag2 & SLIM_STYLE_TYPEMASK) != SLIM_STYLE_TYPE_REPLACEINIT)
				return slim_false;
		} else {
			if ((flag2 & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_REPLACEINIT)
				return slim_false;
		}
	}
	return slim_true;
}

void
TElementStyle_Initialize(TElementStyle *self, TElementStyleClass *in_class)
{
	self->fPix = slim_pix_nil;
}

void
TElementStyle_Tidy(TElementStyle *self, TElementStyleClass *in_class)
{
	TElementStyleTuple *tuple;
	slim_bool remove;
	if (self->fPix == slim_pix_nil)
		return;
	tuple = TElementStyleVarBag_LocateItem(&in_class->fVarBag, self->fPix);
	tuple->fUseCount--;
	remove = (tuple->fUseCount == 0);
	TElementStyleVarBag_UnlocateItem(&in_class->fVarBag, self->fPix);
	if (remove) {
		THash_Remove1(&in_class->fHash, (slim_opaque)self->fPix);
		TElementStyleVarBag_Remove(&in_class->fVarBag, self->fPix);
		TElementStyle_Initialize(self, in_class);
	}
	self->fPix = slim_pix_nil;
}

slim_bool
TElementStyle_Copy(TElementStyle *self, TElementStyle *in_src, TElementStyleClass *in_class)
{
	slim_pix pix;
	TElementStyleTuple *tuple;

	if (in_src->fPix){
		tuple = TElementStyleVarBag_LocateItem(&in_class->fVarBag, in_src->fPix);
		tuple->fUseCount++;
		TElementStyleVarBag_UnlocateItem(&in_class->fVarBag, in_src->fPix);
		pix = in_src->fPix;
	}else{
		pix = slim_pix_nil;
	}
	TElementStyle_Tidy(self, in_class);
	self->fPix = pix;
	return slim_true;
}

slim_bool
ElementStyle_StartInit(TElementStyleInitializer *out_init, TElementStyleClass *in_class,
					   TElementStyle *in_style, TElementStyle *in_parent_style, slim_int in_style_type)
{
	TElementStyleTuple *style_tuple;

	out_init->fFlag = SLIM_FLAG_NONE;
	out_init->fClass = in_class;
	out_init->fStyle = in_style;
	out_init->fPseudo = SLIM_CSS_PSEUDO_NONE;
	TElementStyleReader_Lock(&out_init->fParentStyleReader, in_parent_style, in_class);
	out_init->fNewStyleTuple = slim_memory_alloc(SLIM_CONFIG_ELEMENT_STYLE_TUPLE_SIZE);
	if (out_init->fNewStyleTuple == slim_nil) {
		TElementStyleReader_Unlock(&out_init->fParentStyleReader);
		return slim_false;
	}
	out_init->fNewStyleTuple->fPageFont = slim_pix_nil;
	out_init->fNewStyleTuple->fExistenceFlag = SLIM_FLAG_NONE;
	out_init->fNewStyleTuple->fLen = 0;
	out_init->fStyleType = in_style_type;
	if (in_style->fPix){
		style_tuple = TElementStyleVarBag_LocateItem(&in_class->fVarBag, in_style->fPix);
		out_init->fNewStyleTuple->fPageFont = style_tuple->fPageFont;
		out_init->fNewStyleTuple->fExistenceFlag = style_tuple->fExistenceFlag;
		out_init->fNewStyleTuple->fLen = style_tuple->fLen - cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_EOL];
		slim_memcpy(out_init->fNewStyleTuple->fTuple, &style_tuple->fTuple, out_init->fNewStyleTuple->fLen);
		TElementStyleVarBag_UnlocateItem(&in_class->fVarBag, in_style->fPix);
	}
	return slim_true;
}

slim_bool
ElementStyle_EndInit(TElementStyleInitializer *in_init)
{
	slim_bool ok = slim_true;

	ElementStyle_Init_AddEOL(in_init);
	TElementStyleReader_Unlock(&in_init->fParentStyleReader);
	if ((in_init->fNewStyleTuple->fPageFont == slim_pix_nil) &&
		(in_init->fNewStyleTuple->fLen == cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_EOL])) {
		/* style is empty */
		TElementStyle_Tidy(in_init->fStyle, in_init->fClass);
	} else {
		/* check hash */
		ok = ElementStyle_ShareStyleTuple(in_init->fClass, in_init->fStyle, in_init->fNewStyleTuple, in_init->fNewStyleTuple->fPageFont);
	}
	slim_memory_free(in_init->fNewStyleTuple);
	return ok;
}

void
ElementStyle_AbortInit(TElementStyleInitializer *in_init)
{
	TElementStyleReader_Unlock(&in_init->fParentStyleReader);
	slim_memory_free(in_init->fNewStyleTuple);
}

void
ElementStyle_Init_AddEnum(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag, slim_int in_value)
{
	ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_ENUM, in_flag, in_value);
}

void
ElementStyle_Init_AddEnumOrInteger(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_int in_value_int)
{
	TStyleTuple_Scalar *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_INTEGER, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.Integer = in_value_int;
}

void
ElementStyle_Init_AddEnumOrFloat(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_decimal_fixed_point in_value_float)
{
	TStyleTuple_Scalar *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_FLOAT, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.Float = in_value_float;
}

void
ElementStyle_Init_AddEnumOrBitFlag(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_word in_value_bits)
{
	TStyleTuple_Scalar *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_BITFLAG, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.BitFlag = in_value_bits;
}

void
ElementStyle_Init_SetClearBitFlag(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_word in_value_bits, slim_bool in_set)
{
	TStyleTuple_Scalar *tuple;
	slim_bool allocated = slim_true;

	tuple = ElementStyle_Init_FindTuple(in_init, in_name);
	if (tuple) {
		SLIM_ASSERT(tuple->fType == SLIM_STYLE_TUPLE_BITFLAG);
		allocated = slim_false;
	}
	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_BITFLAG, in_flag, SLIM_STYLE_ENUM_ANON);
	if (tuple == slim_nil)
		return;		/* read-only */
	if (allocated){
		if(in_set)
			tuple->u.BitFlag = in_value_bits;
		else
			tuple->u.BitFlag = SLIM_FLAG_NONE;
	}else{
		if(in_set)
			tuple->u.BitFlag |= in_value_bits;
		else
			tuple->u.BitFlag &= ~in_value_bits;
	}
}

void
ElementStyle_Init_AddEnumOrPix(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, slim_pix in_value_pix)
{
	TStyleTuple_Scalar *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_PIX, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.Pix = in_value_pix;
}

void
ElementStyle_Init_AddEnumOrColor(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, TColor in_value_color)
{
	TStyleTuple_Scalar *tuple;
	SLIM_ASSERT(SLIM_IF_THEN(in_value_enum != SLIM_STYLE_ENUM_ANON,
		(in_flag & SLIM_STYLE_COLORMASK) == SLIM_STYLE_COLOR_NONE));
	SLIM_ASSERT(SLIM_IF_THEN(in_value_enum == SLIM_STYLE_ENUM_ANON,
		(in_flag & SLIM_STYLE_COLORMASK) >= SLIM_STYLE_COLOR_HTML && (in_flag & SLIM_STYLE_COLORMASK) <= SLIM_STYLE_COLOR_RGB));
	/* For backward compatibility */
	if (in_value_enum == SLIM_STYLE_ENUM_ANON && (in_flag & SLIM_STYLE_COLORMASK) == SLIM_STYLE_COLOR_NONE) {
		in_flag &= ~SLIM_STYLE_COLORMASK;
		in_flag |= SLIM_STYLE_COLOR_HEX;
	}
	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_COLOR, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.Color = in_value_color;
}

void
ElementStyle_Init_AddEnumOrString(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, TFixedString in_value_fs)
{
	TStyleTuple_Pointer *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_STRING, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.String = in_value_fs;
}

void
ElementStyle_Init_AddEnumOrURL(TElementStyleInitializer *in_init,
		slim_int in_name, slim_int in_flag, slim_int in_value_enum, TURLString in_value_us)
{
	TStyleTuple_Pointer *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_URL, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	tuple->u.URL = in_value_us;
}

void
ElementStyle_Init_AddEnumOrScalarPair(TElementStyleInitializer *in_init, slim_int in_name, slim_int in_flag,
	slim_int in_value_enum, slim_opaque in_x, slim_opaque in_y, slim_int in_flag_x, slim_int in_flag_y)
{
	TStyleTuple_ScalarPair *tuple;

	tuple = ElementStyle_Init_AllocTuple(in_init, in_name, SLIM_STYLE_TUPLE_SCALARPAIR, in_flag, in_value_enum);
	if (tuple == slim_nil)
		return;		/* read-only */
	SLIM_ASSERT_TYPE(tuple->fFlagX, slim_short);
	SLIM_ASSERT_TYPE(tuple->fFlagY, slim_short);
	tuple->fFlagX = (slim_short)in_flag_x;
	tuple->fFlagY = (slim_short)in_flag_y;
	if (in_flag_x & SLIM_STYLE_SCALARPAIR_FLOAT)
		tuple->fX.uFloat = (slim_decimal_fixed_point)in_x;
	else
		tuple->fX.uInteger = (slim_int)in_x;
	if (in_flag_y & SLIM_STYLE_SCALARPAIR_FLOAT)
		tuple->fY.uFloat = (slim_decimal_fixed_point)in_y;
	else
		tuple->fY.uInteger = (slim_int)in_y;
}

void
ElementStyle_Init_AddTuple(TElementStyleInitializer *in_init, void *in_tuple, slim_int in_flag)
{
	TStyleTuple_Object *tuple_src = in_tuple;
	TStyleTuple_Object *tuple_dest;

	tuple_dest = ElementStyle_Init_AllocTuple(in_init, tuple_src->fName, tuple_src->fType, tuple_src->fFlag,
		tuple_src->fEnum);
	if (tuple_dest == slim_nil)
		return;		/* read-only */
	slim_memcpy((slim_byte *)tuple_dest + SLIM_OFFSETOF(TStyleTuple_Scalar, u),
		(slim_byte *)tuple_src + SLIM_OFFSETOF(TStyleTuple_Scalar, u),
		cSlim_Style_TupleSizeTable[tuple_src->fType] - SLIM_OFFSETOF(TStyleTuple_Scalar, u));
	tuple_dest->fFlag = (slim_byte)((tuple_dest->fFlag & ~SLIM_STYLE_TYPEMASK) | (in_flag & SLIM_STYLE_TYPEMASK));
}

slim_int
ElementStyle_Init_AddTuple_DetermineEffect(TElementStyleInitializer *in_init, void *in_tuple,
										   slim_bool in_replaced, slim_int *out_flag, slim_fixed_point in_mag)
{
	TStyleTuple_Object *tuple_src, *tuple_dest, *tuple;
	TStyleTuple dummy_tuple;
	TStyleEffectInfo info1, info2;
	slim_byte *p, *endp;
	slim_int existence_flag, len, effect;
	slim_bool disp_none = slim_false;

	effect = SLIM_STYLE_EFFECT_NONE;
	*out_flag = SLIM_FLAG_NONE;
	tuple_src = in_tuple;
	tuple_dest = ElementStyle_Init_FindTuple(in_init, tuple_src->fName);

	p = (slim_byte *)in_init->fNewStyleTuple->fTuple;
	len = in_init->fNewStyleTuple->fLen;
	existence_flag = in_init->fNewStyleTuple->fExistenceFlag;
	endp = p + len;

	SLIM_ASSERT(SLIM_IF_THEN(tuple_dest,
		cSlim_Style_TupleSizeTable[tuple_dest->fType] == cSlim_Style_TupleSizeTable[tuple_src->fType]));
	if (tuple_dest == slim_nil) {
		if (TElementStyleTuple_Size(in_init->fNewStyleTuple) + cSlim_Style_TupleSizeTable[SLIM_STYLE_TUPLE_EOL] +
			cSlim_Style_TupleSizeTable[tuple_src->fType] <= SLIM_CONFIG_ELEMENT_STYLE_TUPLE_SIZE) {
			tuple_dest = (TStyleTuple_Object *)endp;
			existence_flag |= SLIM_STYLE_TUPLENAMEHASH(tuple_src->fName);
			len += cSlim_Style_TupleSizeTable[tuple_src->fType];
			if (TElementStyle_CompareTuple(in_init->fStyle, in_init->fClass, (TStyleTuple *)tuple_src, &dummy_tuple)) {
				effect = SLIM_STYLE_EFFECT_NONE;	/* Ugh!: need recompute style? */
				goto add_tuple;
			}
		} else {
			/* error */
			return SLIM_STYLE_EFFECT_NONE;
		}
	} else if (tuple_dest->fFlag & SLIM_STYLE_READONLY) {
		return SLIM_STYLE_EFFECT_NONE;
	} else if (ElementStyle_CheckStyleEquality(in_init->fClass, (TStyleTuple *)tuple_dest, (TStyleTuple *)tuple_src)) {
		return SLIM_STYLE_EFFECT_NONE;
	}

	if (tuple_src->fName != SLIM_STYLE_NAME_DISPLAY) {
		tuple = ElementStyle_Init_FindTuple(in_init, SLIM_STYLE_NAME_DISPLAY);
		if (tuple != slim_nil)
			disp_none = (tuple->fEnum == SLIM_STYLE_ENUM_NONE);
	}
	if (disp_none) {
		effect = SLIM_STYLE_EFFECT_NONE;
	} else if (cSlim_StyleInfo[tuple_src->fName].fInfoFlag & SLIM_STYLEINFO_NONTRIVIAL_EFFECT) {
		TEditorDimensionInfo_Tidy(&info1.fDimensionInfo, in_mag);
		TStyleOutlineEffectInfo_Tidy(&info1.fOutlineEffectInfo);
		info1.fPosition = SLIM_STYLE_ENUM_STATIC;
		info1.fFlag = SLIM_FLAG_NONE;
		while (p < endp) {
			tuple = (TStyleTuple_Object *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			TEditorDimensionInfo_ImportFromTuple(&info1.fDimensionInfo, (TStyleTuple *)tuple);
			TStyleOutlineEffectInfo_ImportFromTuple(&info1.fOutlineEffectInfo, (TStyleTuple *)tuple);
			if (tuple->fName == SLIM_STYLE_NAME_POSITION)
				info1.fPosition = tuple->fEnum;
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
		TStyleEffectInfo_SetChangedFlag(&info1, tuple_src);
		if (info1.fFlag) {
			slim_memcpy(&info2, &info1, sizeof(TStyleEffectInfo));
			TEditorDimensionInfo_ImportFromTuple(&info2.fDimensionInfo, (TStyleTuple *)tuple_src);
			TStyleOutlineEffectInfo_ImportFromTuple(&info2.fOutlineEffectInfo, (TStyleTuple *)tuple_src);
			effect = TStyleEffectInfo_DetermineEffect(&info1, &info2, in_replaced, in_init->fClass, out_flag);
		} else {
			effect = SLIM_STYLE_EFFECT_NONE;
		}
	} else if (cSlim_StyleInfo[tuple_src->fName].fInfoFlag & SLIM_STYLEINFO_NEED_REPAGEMAKE) {
		effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
	} else if (cSlim_StyleInfo[tuple_src->fName].fInfoFlag & SLIM_STYLEINFO_NEED_REFORMAT) {
		effect = SLIM_STYLE_EFFECT_REFORMAT;
		if (tuple_src->fName == SLIM_STYLE_NAME_OVERFLOW_X ||
			tuple_src->fName == SLIM_STYLE_NAME_OVERFLOW_Y) {
			switch (tuple_src->fEnum) {
			default:
				if (len == in_init->fNewStyleTuple->fLen &&
					(tuple_dest->fEnum == SLIM_STYLE_ENUM_HIDDEN ||
					 tuple_dest->fEnum == SLIM_STYLE_ENUM_SCROLL ||
					 tuple_dest->fEnum == SLIM_STYLE_ENUM_AUTO))
					 break;
				/* fall through */
			case SLIM_STYLE_ENUM_VISIBLE:
			case SLIM_STYLE_ENUM_INHERIT:	/* Ugh!: */
				effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
				break;
			}
		} else if (tuple_src->fName == SLIM_STYLE_NAME_OVERFLOW_STYLE) {
			switch (tuple_src->fEnum) {
			default:
				if (len == in_init->fNewStyleTuple->fLen &&
					(tuple_dest->fEnum == SLIM_STYLE_ENUM_MARQUEE_LINE ||
					 tuple_dest->fEnum == SLIM_STYLE_ENUM_MARQUEE_BLOCK))
					 break;
				/* fall through */
			case SLIM_STYLE_ENUM_AUTO:
			case SLIM_STYLE_ENUM_INHERIT:	/* Ugh!: */
				effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
				break;
			}
		}
	} else if (tuple_src->fName == SLIM_STYLE_NAME_CURSOR) {
		effect = SLIM_STYLE_EFFECT_NONE;
		*out_flag |= SLIM_STYLE_EFFECT_FLAG_CURSOR;
	} else {
		effect = SLIM_STYLE_EFFECT_REDRAW;
		if (tuple_src->fName == SLIM_STYLE_NAME_Z_INDEX) {
			*out_flag |= SLIM_STYLE_EFFECT_FLAG_ZINDEX;
		} else if (tuple_src->fName == SLIM_STYLE_NAME_OUTLINE_COLOR) {
			*out_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REDRAW;
		} else if (tuple_src->fName == SLIM_STYLE_NAME_OPACITY) {
			*out_flag |= SLIM_STYLE_EFFECT_FLAG_OPACITY;
		}
	}

add_tuple:
	SLIM_ASSERT_TYPE(tuple_dest->fName, slim_byte);
	SLIM_ASSERT_TYPE(tuple_dest->fType, slim_byte);
	SLIM_ASSERT_TYPE(tuple_dest->fFlag, slim_byte);
	SLIM_ASSERT_TYPE(tuple_dest->fEnum, slim_byte);
	tuple_dest->fName = (slim_byte)tuple_src->fName;
	tuple_dest->fType = (slim_byte)tuple_src->fType;
	tuple_dest->fFlag = (slim_byte)tuple_src->fFlag;
	tuple_dest->fEnum = (slim_byte)tuple_src->fEnum;
	if (SLIM_STYLE_ISFONTPROPERTY(tuple_src->fName))
		in_init->fFlag |= SLIM_STYLE_FONTSPECIFIED;
	slim_memcpy((slim_byte *)tuple_dest + SLIM_OFFSETOF(TStyleTuple_Scalar, u),
		(slim_byte *)tuple_src + SLIM_OFFSETOF(TStyleTuple_Scalar, u),
		cSlim_Style_TupleSizeTable[tuple_src->fType] - SLIM_OFFSETOF(TStyleTuple_Scalar, u));
	in_init->fNewStyleTuple->fLen = len;
	in_init->fNewStyleTuple->fExistenceFlag = existence_flag;
	return effect;
}

void
ElementStyle_Init_Inherit(TElementStyleInitializer *in_init)
{
	slim_byte *p;
	TStyleTuple_Object *tuple;

	if (in_init->fParentStyleReader.fBuf == slim_nil)
		return;
	p = in_init->fParentStyleReader.fBuf;
	for (;;){
		tuple = (TStyleTuple_Object *)p;
		if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
			break;
		if (cSlim_StyleInfo[tuple->fName].fInfoFlag & SLIM_STYLEINFO_TOBEINHERITED)
			ElementStyle_Init_InheritX(in_init, tuple);
		p += cSlim_Style_TupleSizeTable[tuple->fType];
	}
}

void
ElementStyle_Init_AddInherit(TElementStyleInitializer *in_init, slim_int in_name)
{
	TStyleTuple_Object *tuple;

	tuple = TElementStyleReader_FindTuple(&in_init->fParentStyleReader, in_name);
	if (tuple == slim_nil)
		return;
	ElementStyle_Init_InheritX(in_init, tuple);
}

void
ElementStyle_Init_AddDefault(TElementStyleInitializer *in_init, slim_int in_name)
{
	TStyleTuple_Object *tuple;
	slim_byte *next;
	slim_int size;

	/* In fact remove the existing tuple. */
	tuple = ElementStyle_Init_FindTuple(in_init, in_name);
	if (tuple == slim_nil)
		return;
	size = cSlim_Style_TupleSizeTable[tuple->fType];
	next = (slim_byte *)tuple + size;
	slim_memmove(tuple, next, (slim_byte *)in_init->fNewStyleTuple->fTuple + in_init->fNewStyleTuple->fLen - next);
	in_init->fNewStyleTuple->fLen -= size;
}

void
ElementStyle_Init_AddStyle(TElementStyleInitializer *in_init, TElementStyle *in_style)
{
	TElementStyleReader reader;
	slim_byte *p;
	TStyleTuple_Object *tuple, *tuple2;

	TElementStyleReader_Locate(&reader, in_style, in_init->fClass);
	p = reader.fBuf;
	if (p){
		for (;;){
			tuple = (TStyleTuple_Object *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if (tuple->fEnum == SLIM_STYLE_ENUM_INHERIT)
				ElementStyle_Init_AddInherit(in_init, tuple->fName);
			else if ((tuple->fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_REPLACEINIT) {
				tuple2 = ElementStyle_Init_FindTuple(in_init, tuple->fName);
				if (!tuple2 || ((tuple2->fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_BROWSER)) {
					ElementStyle_Init_AddTuple(in_init, tuple, (tuple->fFlag & ~SLIM_STYLE_TYPEMASK) | SLIM_STYLE_TYPE_BROWSER);
				}
			} else
				ElementStyle_Init_AddTuple(in_init, tuple, tuple->fFlag);
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
	TElementStyleReader_Unlocate(&reader);
}

void
ElementStyle_Init_ImportTuple(TElementStyleInitializer *in_init, slim_int in_name, TElementStyleReader *in_reader)
{
	TStyleTuple *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil) {
		ElementStyle_Init_AddDefault(in_init, in_name);
	} else if (tuple->uObject.fEnum != SLIM_STYLE_ENUM_INHERIT) {
		/* Ugh!: which in_init->fStyleTuple or tuple->fFlag should be used for origin? */
		ElementStyle_Init_AddTuple(in_init, tuple, in_init->fStyleType);
	} else {
		/* ignore inherit */
	}
}

slim_bool
TElementStyle_CompareTuple(TElementStyle *self, TElementStyleClass *in_class,
						   TStyleTuple *in_tuple, TStyleTuple *in_dummy_tuple)
{
	TElementStyleReader reader;
	TStyleTuple *tuple;
	slim_bool equal = slim_false;

	TElementStyleReader_Locate(&reader, self, in_class);
	tuple = TElementStyleReader_FindTuple(&reader, in_tuple->uObject.fName);
	if (tuple == slim_nil && ElementStyle_GetInitialStyle(in_class, in_tuple->uObject.fName, in_dummy_tuple))
		tuple = in_dummy_tuple;
	if (tuple != slim_nil)
		equal = ElementStyle_CheckStyleEquality(in_class, in_tuple, tuple);
	TElementStyleReader_Unlocate(&reader);
	return equal;
}

static slim_int
TElementStyle_CompareOverflowTuple(TElementStyle *self, TElementStyleClass *in_class, TStyleTuple *in_tuple)
{
	TElementStyleReader reader;
	TStyleTuple *tuple, dummy_tuple;
	slim_int effect;

	TElementStyleReader_Locate(&reader, self, in_class);
	tuple = TElementStyleReader_FindTuple(&reader, in_tuple->uEnum.fName);
	if (tuple == slim_nil && ElementStyle_GetInitialStyle(in_class, in_tuple->uEnum.fName, &dummy_tuple))
		tuple = &dummy_tuple;
		
	effect = SLIM_STYLE_EFFECT_REFORMAT;
	if(tuple != slim_nil) {
		if (in_tuple->uEnum.fEnum == tuple->uEnum.fEnum) {
			effect = SLIM_STYLE_EFFECT_NONE;
		} else if (in_tuple->uEnum.fEnum == SLIM_STYLE_ENUM_VISIBLE || tuple->uEnum.fEnum == SLIM_STYLE_ENUM_VISIBLE
			|| in_tuple->uEnum.fEnum == SLIM_STYLE_ENUM_INHERIT || tuple->uEnum.fEnum == SLIM_STYLE_ENUM_INHERIT) {
			effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
		}
	}

	TElementStyleReader_Unlocate(&reader);
	return effect;
}

static slim_int
TElementStyle_CompareOverflowStyleTuple(TElementStyle *self, TElementStyleClass *in_class, TStyleTuple *in_tuple)
{
	TElementStyleReader reader;
	TStyleTuple *tuple, dummy_tuple;
	slim_int effect;

	TElementStyleReader_Locate(&reader, self, in_class);
	tuple = TElementStyleReader_FindTuple(&reader, SLIM_STYLE_NAME_OVERFLOW_STYLE);
	if (tuple == slim_nil && ElementStyle_GetInitialStyle(in_class, SLIM_STYLE_NAME_OVERFLOW_STYLE, &dummy_tuple))
		tuple = &dummy_tuple;
	if (tuple == slim_nil) {
		SLIM_ASSERT(slim_false);
		effect = SLIM_STYLE_EFFECT_NONE;
	} else if (in_tuple->uEnum.fEnum == tuple->uEnum.fEnum) {
		effect = SLIM_STYLE_EFFECT_NONE;
	} else if (in_tuple->uEnum.fEnum == SLIM_STYLE_ENUM_AUTO || tuple->uEnum.fEnum == SLIM_STYLE_ENUM_AUTO
		|| in_tuple->uEnum.fEnum == SLIM_STYLE_ENUM_INHERIT || tuple->uEnum.fEnum == SLIM_STYLE_ENUM_INHERIT) {
		effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
	} else {
		effect = SLIM_STYLE_EFFECT_REFORMAT;
	}
	TElementStyleReader_Unlocate(&reader);
	return effect;
}

void
TElementStyleReader_Lock(TElementStyleReader *out_reader, TElementStyle *in_style, TElementStyleClass *in_class)
{
	out_reader->fClass = in_class;
	out_reader->fStyle = in_style;
	out_reader->fStyleTuple = slim_nil;
	out_reader->fPageFont = slim_pix_nil;
	out_reader->fBuf = slim_nil;
	out_reader->fExistenceFlag = SLIM_FLAG_NONE;
	
	if (in_style->fPix) {
		out_reader->fStyleTuple = TElementStyleVarBag_LockItem(&in_class->fVarBag, in_style->fPix);
		out_reader->fPageFont = out_reader->fStyleTuple->fPageFont;
		out_reader->fBuf = (slim_byte*)&out_reader->fStyleTuple->fTuple;
		out_reader->fExistenceFlag = out_reader->fStyleTuple->fExistenceFlag;
	}
}

void
TElementStyleReader_Unlock(TElementStyleReader *in_reader)
{
	if (in_reader->fStyleTuple)
		TElementStyleVarBag_UnlockItem(&in_reader->fClass->fVarBag, in_reader->fStyle->fPix);
}

void
TElementStyleReader_Locate(TElementStyleReader *out_reader, TElementStyle *in_style, TElementStyleClass *in_class)
{
	out_reader->fClass = in_class;
	out_reader->fStyle = in_style;
	out_reader->fStyleTuple = slim_nil;
	out_reader->fPageFont = slim_pix_nil;
	out_reader->fBuf = slim_nil;
	out_reader->fExistenceFlag = SLIM_FLAG_NONE;
	
	if (in_style->fPix) {
		out_reader->fStyleTuple = TElementStyleVarBag_LocateItem(&in_class->fVarBag, in_style->fPix);
		out_reader->fPageFont = out_reader->fStyleTuple->fPageFont;
		out_reader->fBuf = (slim_byte*)&out_reader->fStyleTuple->fTuple;
		out_reader->fExistenceFlag = out_reader->fStyleTuple->fExistenceFlag;
	}
}

#ifdef SLIM_CONFIG_MEMORY_DEBUG
void
TElementStyleReader_Unlocate(TElementStyleReader *in_reader)
{
	if (in_reader->fStyleTuple)
		TElementStyleVarBag_UnlocateItem(&in_reader->fClass->fVarBag, in_reader->fStyle->fPix);
}
#endif

void
TElementStyleReader_StartModify(TElementStyleReader *out_reader, TElementStyle *in_style, TElementStyleClass *in_class)
{
	out_reader->fClass = in_class;
	out_reader->fStyle = in_style;
	out_reader->fStyleTuple = slim_nil;
	out_reader->fPageFont = slim_pix_nil;
	out_reader->fBuf = slim_nil;
	out_reader->fExistenceFlag = SLIM_FLAG_NONE;
	
	if (in_style->fPix) {
		TElementStyleTuple *style_tuple;
		style_tuple = TElementStyleVarBag_LockItem(&in_class->fVarBag, in_style->fPix);
		out_reader->fStyleTuple = slim_memory_alloc(TElementStyleTuple_Size(style_tuple));
		out_reader->fPageFont = style_tuple->fPageFont;
		if (out_reader->fStyleTuple) {
			slim_memcpy(out_reader->fStyleTuple, style_tuple, TElementStyleTuple_Size(style_tuple));
			out_reader->fBuf = (slim_byte*)out_reader->fStyleTuple->fTuple;
			out_reader->fExistenceFlag = style_tuple->fExistenceFlag;
		}
		/* if memory error, treat as no style */
		TElementStyleVarBag_UnlockItem(&in_class->fVarBag, in_style->fPix);
	}
}

slim_bool
TElementStyleReader_EndModify(TElementStyleReader *in_reader)
{
	slim_bool ok = slim_true;
	if (in_reader->fStyleTuple || in_reader->fPageFont) {
		ok = ElementStyle_ShareStyleTuple(in_reader->fClass, in_reader->fStyle, in_reader->fStyleTuple, in_reader->fPageFont);
		if (in_reader->fStyleTuple)
			slim_memory_free(in_reader->fStyleTuple);
	}
	return ok;
}

void *
TElementStyleReader_FindTuple(TElementStyleReader *in_reader, slim_int in_name)
{
	slim_byte *p;
	TStyleTuple_Object *tuple;

	if (!(in_reader->fExistenceFlag & SLIM_STYLE_TUPLENAMEHASH(in_name)) || in_reader->fBuf == slim_nil)
		return slim_nil;
	p = in_reader->fBuf;
	for (;;){
		tuple = (TStyleTuple_Object *)p;
		if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
			break;
		if (tuple->fName == in_name)
			return tuple;
		p += cSlim_Style_TupleSizeTable[tuple->fType];
	}
	return slim_nil;
}

slim_bool
TElementStyleReader_Enum(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value)
{
	TStyleTuple_Enum *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	*out_value = tuple->fEnum;
	return slim_true;
}

slim_bool
TElementStyleReader_Integer(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_value, slim_int *out_unit)
{
	TStyleTuple_Scalar *tuple;
	slim_int unit;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	unit = (tuple->fFlag & SLIM_STYLE_UNITMASK);
	if (out_unit)
		*out_unit = unit;
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		*out_value = SLIM_DECIMAL_FIXED_POINT_NUMER(tuple->u.Float);	/* Ugh!: */
	} else {
		*out_value = tuple->u.Integer;
	}
	return slim_true;
}

slim_bool
TElementStyleReader_EnumOrInteger(TElementStyleReader *in_reader, slim_int in_name,
		slim_int *out_value_enum, slim_int *out_value_int, slim_int *out_unit)
{
	TStyleTuple_Scalar *tuple;
	slim_int unit;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	unit = (tuple->fFlag & SLIM_STYLE_UNITMASK);
	if (out_unit)
		*out_unit = unit;
	*out_value_enum = tuple->fEnum;
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		*out_value_int = SLIM_DECIMAL_FIXED_POINT_NUMER(tuple->u.Float);	/* Ugh!: */
	} else {
		*out_value_int = tuple->u.Integer;
	}
	return slim_true;
}

slim_bool
TElementStyleReader_EnumOrScalarPair(TElementStyleReader *in_reader, slim_int in_name, slim_int in_edge,
		slim_int *out_value_enum, slim_opaque *out_value, slim_int *out_unit)
{
	TStyleTuple_ScalarPair *tuple;
	slim_int unit;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	*out_value_enum = tuple->fEnum;
	if (in_edge == SLIM_STYLE_X) {
		unit = (tuple->fFlagX & SLIM_STYLE_UNITMASK);
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			SLIM_ASSERT((tuple->fFlagX & SLIM_STYLE_SCALARPAIR_FLOAT) != SLIM_FLAG_NONE);
			*out_value = (slim_opaque)tuple->fX.uFloat;
		} else {
			SLIM_ASSERT((tuple->fFlagX & SLIM_STYLE_SCALARPAIR_FLOAT) == SLIM_FLAG_NONE);
			*out_value = (slim_opaque)tuple->fX.uInteger;
		}
	} else {
		unit = (tuple->fFlagY & SLIM_STYLE_UNITMASK);
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			SLIM_ASSERT((tuple->fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) != SLIM_FLAG_NONE);
			*out_value = (slim_opaque)tuple->fY.uFloat;
		} else {
			SLIM_ASSERT((tuple->fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) == SLIM_FLAG_NONE);
			*out_value = (slim_opaque)tuple->fY.uInteger;
		}
	}
	if (out_unit)
		*out_unit = unit;
	return slim_true;
}

/* for TElementStyle_GrayscaleColorIndex() */
slim_bool
TElementStyleReader_IntegerPair(TElementStyleReader *in_reader, slim_int in_name, 
							  slim_int *out_value_x, slim_int *out_value_y)
{
	TStyleTuple_ScalarPair *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	SLIM_ASSERT((tuple->fFlagX & SLIM_STYLE_SCALARPAIR_FLOAT) == SLIM_FLAG_NONE);
	SLIM_ASSERT((tuple->fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) == SLIM_FLAG_NONE);
	if (out_value_x)
		*out_value_x = tuple->fX.uInteger;
	if (out_value_y)
		*out_value_y = tuple->fY.uInteger;
	return slim_true;
}

slim_bool
TElementStyleReader_BitFlag(TElementStyleReader *in_reader, slim_int in_name, slim_word *out_value)
{
	TStyleTuple_Scalar *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	*out_value = tuple->u.BitFlag;
	return slim_true;
}

slim_bool
TElementStyleReader_EnumOrURL(TElementStyleReader *in_reader, slim_int in_name,
	slim_int *out_value_enum, TURLString *out_value_url)
{
	TStyleTuple_Pointer *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	SLIM_ASSERT(tuple->fType == SLIM_STYLE_TUPLE_URL);
	*out_value_enum = tuple->fEnum;
	*out_value_url = tuple->u.URL;
	return slim_true;
}

static void
TElementStyleReader_ResolveColorValue(TElementStyleReader *self, TStyleTuple_Scalar *in_tuple, TColor *out_value)
{
	THTMLColorInfo *htcol_info;
	TCSSSysColorInfo *syscol_info;
	TColor *color_table;
	SLIM_ASSERT(SLIM_IF_THEN(in_tuple->fEnum != SLIM_STYLE_ENUM_ANON, (in_tuple->fFlag & SLIM_STYLE_COLORMASK) == SLIM_STYLE_COLOR_NONE));
	SLIM_ASSERT(SLIM_IF_THEN(in_tuple->fEnum == SLIM_STYLE_ENUM_ANON, (in_tuple->fFlag & SLIM_STYLE_COLORMASK) >= SLIM_STYLE_COLOR_HTML && (in_tuple->fFlag & SLIM_STYLE_COLORMASK) <= SLIM_STYLE_COLOR_RGB));
	switch (in_tuple->fFlag & SLIM_STYLE_COLORMASK) {
	case SLIM_STYLE_COLOR_HTML:
		SLIM_ASSERT(in_tuple->u.Integer >= 0 && in_tuple->u.Integer < SLIM_TKID_HTCL_ENUMS);
		htcol_info = HTMLColorInfo_GetItem(in_tuple->u.Integer);
		*out_value = htcol_info->fColor;
		break;
	case SLIM_STYLE_COLOR_SYSTEM:
		SLIM_ASSERT(in_tuple->u.Integer >= 0 && in_tuple->u.Integer < SLIM_TKID_CSSSC_ENUMS);
		syscol_info = CSSSysColorInfo_GetItem(in_tuple->u.Integer);
		color_table = self->fClass->fCSSParser->fClass->fSystemColorTable;
		if (color_table) {
			*out_value = color_table[syscol_info->fBase.fID];
		} else {
			*out_value = syscol_info->fColor;
		}
		break;
	case SLIM_STYLE_COLOR_SMALLHEX:
	case SLIM_STYLE_COLOR_HEX:
	case SLIM_STYLE_COLOR_RGB:
		*out_value = in_tuple->u.Color;
		break;
	default:
		SLIM_ASSERT(slim_false);
		*out_value = SLIM_COLOR_BLACK;
		break;
	}
}

slim_bool
TElementStyleReader_XColor(TElementStyleReader *in_reader, slim_int in_name, slim_int *out_color_enum, TColor *out_color_value)
{
	TStyleTuple_Scalar *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	if (tuple->fEnum == SLIM_STYLE_ENUM_ANON)
		TElementStyleReader_ResolveColorValue(in_reader, tuple, out_color_value);
	else
		*out_color_value = SLIM_COLOR_BLACK; /* for safety */
	*out_color_enum = tuple->fEnum;
	return slim_true;
}

slim_bool
TElementStyleReader_String(TElementStyleReader *in_reader, slim_int in_name, TFixedString *out_value)
{
	TStyleTuple_Pointer *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, in_name);
	if (tuple == slim_nil)
		return slim_false;
	SLIM_ASSERT(tuple->fType == SLIM_STYLE_TUPLE_STRING);
	*out_value = tuple->u.String;
	return slim_true;
}

void
TElementStyleReader_Font(TElementStyleReader *in_reader, TFixedString *out_font_family,
						 TFontStyle *out_font_style, slim_decimal_fixed_point *out_fp_font_size)
{
	TStyleTuple_Scalar *tuple;
	TFixedString font_family;
	TFontStyle font_style;
	slim_int e;

	font_family = slim_nil;
	font_style.fFontSize = in_reader->fClass->fPreference->fFontSize;
	font_style.fFontSizeAdjust = 0;
	font_style.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
	font_style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
	font_style.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
	font_style.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;

	tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_FONT_SIZE);
	if (tuple != slim_nil && tuple->fEnum == SLIM_STYLE_ENUM_ANON) {
		if (tuple->fType == SLIM_STYLE_TUPLE_FLOAT) {
			*out_fp_font_size = tuple->u.Float;
			SLIM_ASSERT(*out_fp_font_size >= 0);
			font_style.fFontSize = slim_www_adjust_coord(
				SLIM_DECIMAL_FIXED_POINT_NUMER(tuple->u.Float), 1,
				SLIM_DECIMAL_FIXED_POINT_DENOM(tuple->u.Float));
		} else {
			SLIM_ASSERT(tuple->fType == SLIM_STYLE_TUPLE_INTEGER);
			font_style.fFontSize = tuple->u.Integer;
			*out_fp_font_size = 0;	/* not use fixed point */
		}
	} else {
		*out_fp_font_size = 0;	/* not use fixed point */
	}
	if (TElementStyleReader_Enum(in_reader, SLIM_STYLE_NAME_FONT_WEIGHT, &e)){
		SLIM_ASSERT(e != SLIM_STYLE_ENUM_ANON);
		font_style.fFontWeight = (slim_byte)e;	SLIM_ASSERT_TYPE(font_style.fFontWeight, slim_byte);
		/* Ugh!: SLIM_FONT_WEIGHT_100 (guibase.h) and SLIM_STYLE_ENUM_100 (style.h) just happends to be the same */
		/* Ugh!: take care of bolder, lighter */
	}
	if (TElementStyleReader_Enum(in_reader, SLIM_STYLE_NAME_FONT_STYLE, &e)){
		SLIM_ASSERT(e != SLIM_STYLE_ENUM_ANON);
		switch (e){
		case SLIM_STYLE_ENUM_ITALIC:	font_style.fFontStyle = SLIM_FONT_STYLE_ITALIC; break;
		case SLIM_STYLE_ENUM_OBLIQUE:	font_style.fFontStyle = SLIM_FONT_STYLE_OBLIQUE; break;
		}
	}
	if (TElementStyleReader_Enum(in_reader, SLIM_STYLE_NAME_FONT_VARIANT, &e)){
		SLIM_ASSERT(e != SLIM_STYLE_ENUM_ANON);
		if (e == SLIM_STYLE_ENUM_SMALL_CAPS)
			font_style.fFontVariant = SLIM_FONT_VARIANT_SMALLCAPS;
	}
	TElementStyleReader_String(in_reader, SLIM_STYLE_NAME_FONT_FAMILY, &font_family);
	if (font_family == slim_nil) {
		font_family = in_reader->fClass->fPreference->fFontFamily;
	}

	*out_font_family = font_family;
	slim_memcpy(out_font_style, &font_style, sizeof(TFontStyle));
}

/* accessor */

slim_bool
TElementStyleReader_IsInherit(TElementStyleReader *self, slim_int in_style)
{
	slim_int value;

	if (!TElementStyleReader_Enum(self, in_style, &value))
		value = SLIM_STYLE_ENUM_ANON;
	return (value == SLIM_STYLE_ENUM_INHERIT);
}

slim_int
TElementStyleReader_Display(TElementStyleReader *self)
{
	slim_int value;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_DISPLAY, &value))
		value = self->fClass->fPreference->fDisplay;
	return value;
}

slim_int
TElementStyleReader_Float(TElementStyleReader *self)
{
	slim_int value;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_FLOAT, &value))
		value = self->fClass->fPreference->fFloat;
	return value;
}

slim_int
TElementStyleReader_Position(TElementStyleReader *self)
{
	slim_int value;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_POSITION, &value))
		value = self->fClass->fPreference->fPosition;
	return value;
}

void
ElementStyle_DefaultFont(TElementStyleClass *in_class, TFixedString *out_font_family, TFontStyle *out_font_style)
{
	*out_font_family = in_class->fPreference->fFontFamily;
	out_font_style->fFontSize = in_class->fPreference->fFontSize;
	out_font_style->fFontSizeAdjust = 0;
	out_font_style->fFontStretch = SLIM_FONT_STRETCH_NORMAL;
	out_font_style->fFontStyle = SLIM_FONT_STYLE_NORMAL;
	out_font_style->fFontVariant = SLIM_FONT_VARIANT_NORMAL;
	out_font_style->fFontWeight = SLIM_FONT_WEIGHT_NORMAL;
}

slim_int
TElementStyleReader_InputRequired(TElementStyleReader *self)
{
	slim_int e;
	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_WAP_INPUT_REQUIRED, &e))
		e = SLIM_STYLE_ENUM_NONE;
	return e;
}

void
TElementStyleReader_InputFormat(TElementStyleReader *self, TFixedString *out_input_format)
{
	*out_input_format = slim_nil;
	TElementStyleReader_String(self, SLIM_STYLE_NAME_WAP_INPUT_FORMAT, out_input_format);
}
#ifdef SLIM_CONFIG_CSS_PROPERITY_INPUT_FORMAT

slim_int
TElementStyleReader_InputFormatCSS(TElementStyleReader *self)
{
	slim_bool ret = slim_false;
	slim_int   e;
	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_INPUT_FORMAT, &e)){
/*
			switch(in_format){
				case SLIM_STYLE_ENUM_NUMERIC:
					{
						*out_input_format = FixedString_NewCS(SLIM_T("[numeric]"));;
					}
					break;
				case SLIM_STYLE_ENUM_ALPHA_NUMERIC:
						*out_input_format = FixedString_NewCS(SLIM_T("[alpha-numeric]"));;
					break;
				default:

					break;
			}
*/			
		e = SLIM_STYLE_ENUM_NONE;
	}

	return e;
}

#endif

void
TElementStyleReader_LineHeight(TElementStyleReader *self, slim_int in_normal_px,
							   slim_int *out_px, slim_int *out_ratio_numer, slim_int *out_ratio_denom)
{
	TStyleTuple *tuple;
	slim_int px;
	slim_int ratio_numer, ratio_denom;

	if (in_normal_px >= 0) {
		px = in_normal_px;
		ratio_numer = ratio_denom = -1;
	} else {
		px = -1;
		ratio_numer = self->fClass->fPreference->fLineHeight[0];
		ratio_denom = self->fClass->fPreference->fLineHeight[1];
	}
	tuple = TElementStyleReader_FindTuple(self, SLIM_STYLE_NAME_LINE_HEIGHT);
	if (tuple){
		if (tuple->uObject.fEnum == SLIM_STYLE_ENUM_ANON){
			switch (tuple->uObject.fType){
			case SLIM_STYLE_TUPLE_INTEGER:
				SLIM_ASSERT((tuple->uObject.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PX);
				px = tuple->uScalar.u.Integer;
				ratio_numer = ratio_denom = -1;
				break;
			case SLIM_STYLE_TUPLE_FLOAT:
				SLIM_ASSERT((tuple->uObject.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_NONE);
				ratio_numer = SLIM_DECIMAL_FIXED_POINT_NUMER(tuple->uScalar.u.Float);
				ratio_denom = SLIM_DECIMAL_FIXED_POINT_DENOM(tuple->uScalar.u.Float);
				px = -1;
				break;
			default:
				SLIM_ASSERT(slim_false);
			}
		}else{
			SLIM_ASSERT(tuple->uObject.fEnum == SLIM_STYLE_ENUM_NORMAL);
		}
	}
	*out_px = px;
	*out_ratio_numer = ratio_numer;
	*out_ratio_denom = ratio_denom;
}

void
TElementStyleReader_VerticalAlign(TElementStyleReader *self, slim_int *out_enum, slim_int *out_n, slim_int *out_unit)
{
	slim_int e, n, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_VERTICAL_ALIGN, &e, &n, &unit))
		e = self->fClass->fPreference->fVerticalAlign;
	SLIM_ASSERT(SLIM_IF_THEN(e == SLIM_STYLE_ENUM_ANON,
		unit == SLIM_STYLE_UNIT_PX || unit == SLIM_STYLE_UNIT_PERCENT));
	if (e != SLIM_STYLE_ENUM_ANON){
		n = 0;
		unit = SLIM_STYLE_UNIT_PX;
	}
	*out_enum = e;
	*out_n = n;
	*out_unit = unit;
}

slim_int
TElementStyleReader_VerticalAlignTable(TElementStyleReader *self)
{
	slim_int e, n, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_VERTICAL_ALIGN, &e, &n, &unit))
		e = SLIM_STYLE_ENUM_ANON;
	switch (e) {
	case SLIM_STYLE_ENUM_ANON:
	case SLIM_STYLE_ENUM_TOP:
	case SLIM_STYLE_ENUM_BOTTOM:
	case SLIM_STYLE_ENUM_MIDDLE:
	case SLIM_STYLE_ENUM_BASELINE:
		return e;
	case SLIM_STYLE_ENUM_TEXT_TOP:
	case SLIM_STYLE_ENUM_TEXT_BOTTOM:
	case SLIM_STYLE_ENUM_SUPER:
	case SLIM_STYLE_ENUM_SUB:
		return SLIM_STYLE_ENUM_BASELINE;
	default:
		return self->fClass->fPreference->fVerticalAlignTable;
	}
}

TColor
TElementStyleReader_BackgroundColor(TElementStyleReader *self)
{
	TColor color;
	slim_int e;

	if (!TElementStyleReader_XColor(self, SLIM_STYLE_NAME_BACKGROUND_COLOR, &e, &color)) {
		color = self->fClass->fPreference->fBackGroundColor;
	} else {
		SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
	}
	return color;
}

slim_int
TElementStyleReader_BackgroundRepeat(TElementStyleReader *self)
{
	slim_int value;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_BACKGROUND_REPEAT, &value))
		value = self->fClass->fPreference->fBackGroundRepeat;
	return value;
}

slim_int
TElementStyleReader_BackgroundAttachment(TElementStyleReader *self)
{
	slim_int value;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_BACKGROUND_ATTACHMENT, &value))
		value = self->fClass->fPreference->fBackGroundAttachment;
	return value;
}

TURLString
TElementStyleReader_BackgroundImage(TElementStyleReader *self)
{
	slim_int e;
	TURLString url;

	if (!TElementStyleReader_EnumOrURL(self, SLIM_STYLE_NAME_BACKGROUND_IMAGE, &e, &url))
		e = SLIM_STYLE_ENUM_NONE;
	if (e == SLIM_STYLE_ENUM_NONE)
		url = slim_nil;
	return url;
}

slim_int
TElementStyleReader_BackgroundPosition(TElementStyleReader *self, slim_int in_edge, slim_int *out_unit)
{
	slim_opaque val;
	slim_int e, unit;

	if (!TElementStyleReader_EnumOrScalarPair(self, SLIM_STYLE_NAME_BACKGROUND_POSITION, in_edge, &e, &val, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e == SLIM_STYLE_ENUM_AUTO){
		*out_unit = SLIM_STYLE_UNIT_PERCENT;
		return 0;
	}
	SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
	*out_unit = unit;
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		return SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)val);	/* Ugh!: */
	return (slim_int)val;
}

TColor
TElementStyleReader_Color(TElementStyleReader *self)
{
	TColor color;
	slim_int e;

	if (!TElementStyleReader_XColor(self, SLIM_STYLE_NAME_COLOR, &e, &color)) {
		color = self->fClass->fPreference->fColor;
	} else {
		SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
	}
	return color;
}

slim_bool
TElementStyleReader_LineColor(TElementStyleReader *in_reader, TColor *out_value)
{
	TStyleTuple_Scalar *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_LINE_COLOR);
	if (tuple == slim_nil)
		return slim_false;
	SLIM_ASSERT(tuple->fType == SLIM_STYLE_TUPLE_COLOR);
	if (tuple->fEnum == SLIM_STYLE_ENUM_NONE)
		return slim_false;
	TElementStyleReader_ResolveColorValue(in_reader, tuple, out_value);
	return slim_true;
}

/* -1 means auto */
slim_int
TElementStyleReader_Width(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_WIDTH, &e, &px, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e == SLIM_STYLE_ENUM_AUTO)
		return -1;
	SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
	*out_unit = unit;
	return px;
}

/* -1 means auto */
slim_int
TElementStyleReader_Height(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_HEIGHT, &e, &px, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e == SLIM_STYLE_ENUM_AUTO)
		return -1;
	SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
	*out_unit = unit;
	return px;
}

slim_int
TElementStyleReader_MaxWidth(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_MAX_WIDTH, &e, &px, &unit))
		e = SLIM_STYLE_ENUM_NONE;
	if (e == SLIM_STYLE_ENUM_NONE) {
		*out_unit = SLIM_STYLE_UNIT_PX;
		return SLIM_INT_MAX;
	}
	*out_unit = unit;
	return px;
}

slim_int
TElementStyleReader_MaxHeight(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_MAX_HEIGHT, &e, &px, &unit))
		e = SLIM_STYLE_ENUM_NONE;
	if (e == SLIM_STYLE_ENUM_NONE) {
		*out_unit = SLIM_STYLE_UNIT_PX;
		return SLIM_INT_MAX;
	}
	*out_unit = unit;
	return px;
}

slim_int
TElementStyleReader_MinWidth(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_MIN_WIDTH, &e, &px, &unit)) {
		*out_unit = SLIM_STYLE_UNIT_PX;
		return 0;
	}
	*out_unit = unit;
	return px;
}

slim_int
TElementStyleReader_MinHeight(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_MIN_HEIGHT, &e, &px, &unit)) {
		*out_unit = SLIM_STYLE_UNIT_PX;
		return 0;
	}
	*out_unit = unit;
	return px;
}

slim_int
TElementStyleReader_TextAlign(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_TEXT_ALIGN, &e))
		e = self->fClass->fPreference->fTextAlign;
	return e;
}

slim_int
TElementStyleReader_WhiteSpace(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_WHITE_SPACE, &e))
		e = self->fClass->fPreference->fWhiteSpace;
	return e;
}

void
TElementStyleReader_Edge(TElementStyleReader *self, slim_int in_edge_name,
		slim_int *out_e, slim_int *out_n, slim_int *out_unit)
{
	slim_int e, n, unit;

	if (!TElementStyleReader_EnumOrInteger(self, in_edge_name, &e, &n, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	*out_e = e; *out_n = n; *out_unit = unit;
}

slim_int
TElementStyleReader_OffsetX(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	/* Ugh!: RtL */
	if (TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_LEFT, &e, &px, &unit)
		&& e != SLIM_STYLE_ENUM_AUTO) {
		SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
		*out_unit = unit;
		return px;
	}
	if (TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_RIGHT, &e, &px, &unit)
		&& e != SLIM_STYLE_ENUM_AUTO) {
		SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
		*out_unit = unit;
		return -px;
	}
	*out_unit = SLIM_STYLE_UNIT_PX;
	return 0;
}

slim_int
TElementStyleReader_OffsetY(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int e, px, unit;

	if (TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_TOP, &e, &px, &unit)
		&& e != SLIM_STYLE_ENUM_AUTO) {
		SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
		*out_unit = unit;
		return px;
	}
	if (TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_BOTTOM, &e, &px, &unit)
		&& e != SLIM_STYLE_ENUM_AUTO) {
		SLIM_ASSERT(e == SLIM_STYLE_ENUM_ANON);
		*out_unit = unit;
		return -px;
	}
	*out_unit = SLIM_STYLE_UNIT_PX;
	return 0;
}

slim_word
TElementStyleReader_TextDecoration(TElementStyleReader *self)
{
	slim_word n1, n2;

	if (!TElementStyleReader_BitFlag(self, SLIM_STYLE_NAME_TEXT_DECORATION, &n1))
		n1 = SLIM_FLAG_NONE;
	if (!TElementStyleReader_BitFlag(self, SLIM_STYLE_NAME_X_TEXT_STATE, &n2))	/* Ugh!: */
		n2 = SLIM_FLAG_NONE;
	return (n1 | n2);
}

void
TElementStyleReader_ZIndex(TElementStyleReader *self, slim_int *out_e, slim_int *out_n)
{
	slim_int e, n;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_Z_INDEX, &e, &n, slim_nil))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e != SLIM_STYLE_ENUM_ANON)
		n = 0;
	*out_e = e; *out_n = n;
}

void
TElementStyleReader_BorderColor(TElementStyleReader *self, TColor *out_val)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;
	TColor color;
	const slim_int in_base = SLIM_STYLE_NAME_BORDER_TOP_COLOR;

	/* default color */
	if (self->fClass->fFlag & SLIM_STYLE_FLAG_BORDERCOLOR_SPECIAL) {
		color = self->fClass->fPreference->fBorderColor;
	} else {
		color = TElementStyleReader_Color(self); /* if border color is not specified, use color property */
	}
	out_val[0] = out_val[1] = out_val[2] = out_val[3] = color;
	
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH(in_base) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_RIGHT) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_BOTTOM) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_LEFT))) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;){
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if ((in_base <= tuple->fName) && (tuple->fName <= in_base + SLIM_STYLE_LEFT)) {
				TElementStyleReader_ResolveColorValue(self, tuple, &out_val[tuple->fName - in_base]);
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
}

void
TElementStyleReader_BorderStyle(TElementStyleReader *self, slim_int *out_val)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;
	const slim_int in_base = SLIM_STYLE_NAME_BORDER_TOP_STYLE;

	/* default */
	out_val[0] = out_val[1] = out_val[2] = out_val[3] = self->fClass->fPreference->fBorderStyle;
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH(in_base) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_RIGHT) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_BOTTOM) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_LEFT))) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;){
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if ((in_base <= tuple->fName) && (tuple->fName <= in_base + SLIM_STYLE_LEFT)) {
				out_val[tuple->fName - in_base] = tuple->fEnum;
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
}

void
TElementStyleReader_BorderWidth(TElementStyleReader *self, slim_int *out_val, slim_fixed_point in_mag)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;
	slim_int style[SLIM_STYLE_EDGES];
	const slim_int in_base = SLIM_STYLE_NAME_BORDER_TOP_WIDTH;
	const slim_int style_base = SLIM_STYLE_NAME_BORDER_TOP_STYLE;
	slim_int i, default_width;

	/* default */
	default_width = self->fClass->fCSSParser->fConvertValue.fMedium;
	if (SLIM_FIXED_POINT_NUMER(in_mag) != SLIM_FIXED_POINT_DENOM(in_mag))
		default_width = slim_www_adjust_coord2(default_width, SLIM_FIXED_POINT_NUMER(in_mag), SLIM_FIXED_POINT_DENOM(in_mag));
	out_val[0] = out_val[1] = out_val[2] = out_val[3] = default_width;
	style[0] = style[1] = style[2] = style[3] = self->fClass->fPreference->fBorderStyle;
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH(in_base) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_RIGHT) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_BOTTOM) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_LEFT) |
								  SLIM_STYLE_TUPLENAMEHASH(style_base) |
								  SLIM_STYLE_TUPLENAMEHASH(style_base + SLIM_STYLE_RIGHT) |
								  SLIM_STYLE_TUPLENAMEHASH(style_base + SLIM_STYLE_BOTTOM) |
								  SLIM_STYLE_TUPLENAMEHASH(style_base + SLIM_STYLE_LEFT))) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;){
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if ((in_base <= tuple->fName) && (tuple->fName <= in_base + SLIM_STYLE_LEFT)) {
				out_val[tuple->fName - in_base] = tuple->u.Integer;
			} else if ((style_base <= tuple->fName) && (tuple->fName <= style_base + SLIM_STYLE_LEFT)) {
				style[tuple->fName - style_base] = tuple->fEnum;
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
	for (i=0; i<SLIM_STYLE_EDGES; i++) {
		if (style[i] == SLIM_STYLE_ENUM_NONE || style[i] == SLIM_STYLE_ENUM_HIDDEN)
			out_val[i] = 0;
	}
}

void
TElementStyleReader_TCellBorderWidthStyle(TElementStyleReader *self, slim_int in_framerules,
	slim_int *out_width, slim_int *out_style)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;
	slim_int i;

	/* default */
	out_width[0] = out_width[1] = out_width[2] = out_width[3] = self->fClass->fCSSParser->fConvertValue.fMedium;
	out_style[0] = out_style[1] = out_style[2] = out_style[3] = self->fClass->fPreference->fBorderStyle;
	if ((in_framerules & (SLIM_TCELLEDGE_FLAG_FRAME_ABOVE|SLIM_TCELLEDGE_FLAG_RULES_ROWS)) ==
		(SLIM_TCELLEDGE_FLAG_FRAME_ABOVE|SLIM_TCELLEDGE_FLAG_RULES_ROWS)) {
		out_width[SLIM_STYLE_TOP] = 1;
		out_style[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_INSET;
	}
	if ((in_framerules & (SLIM_TCELLEDGE_FLAG_FRAME_RHS|SLIM_TCELLEDGE_FLAG_RULES_COLS)) ==
		(SLIM_TCELLEDGE_FLAG_FRAME_RHS|SLIM_TCELLEDGE_FLAG_RULES_COLS)) {
		out_width[SLIM_STYLE_RIGHT] = 1;
		out_style[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_INSET;
	}
	if ((in_framerules & (SLIM_TCELLEDGE_FLAG_FRAME_BELOW|SLIM_TCELLEDGE_FLAG_RULES_ROWS)) ==
		(SLIM_TCELLEDGE_FLAG_FRAME_BELOW|SLIM_TCELLEDGE_FLAG_RULES_ROWS)) {
		out_width[SLIM_STYLE_BOTTOM] = 1;
		out_style[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_INSET;
	}
	if ((in_framerules & (SLIM_TCELLEDGE_FLAG_FRAME_LHS|SLIM_TCELLEDGE_FLAG_RULES_COLS)) ==
		(SLIM_TCELLEDGE_FLAG_FRAME_LHS|SLIM_TCELLEDGE_FLAG_RULES_COLS)) {
		out_width[SLIM_STYLE_LEFT] = 1;
		out_style[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_INSET;
	}
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH_BORDERWIDTH|SLIM_STYLE_TUPLENAMEHASH_BORDERSTYLE)) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;){
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if (SLIM_STYLE_ISBORDERWIDTH(tuple->fName)) {
				out_width[tuple->fName - SLIM_STYLE_NAME_BORDER_TOP_WIDTH] = tuple->u.Integer;
			} else if (SLIM_STYLE_ISBORDERSTYLE(tuple->fName)) {
				out_style[tuple->fName - SLIM_STYLE_NAME_BORDER_TOP_STYLE] = tuple->fEnum;
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
	for (i = 0; i < SLIM_STYLE_EDGES; i++) {
		if (out_style[i] == SLIM_STYLE_ENUM_NONE || out_style[i] == SLIM_STYLE_ENUM_HIDDEN)
			out_width[i] = 0;
	}
}

slim_int
TElementStyleReader_BorderCollapse(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_BORDER_COLLAPSE, &e))
		e = self->fClass->fPreference->fBorderCollapse;
	return e;
}

void
TElementStyleReader_OutlineColor(TElementStyleReader *self, slim_int *out_color_enum, TColor *out_color_value)
{
	if (!TElementStyleReader_XColor(self, SLIM_STYLE_NAME_OUTLINE_COLOR, out_color_enum, out_color_value)) {
		*out_color_value = TElementStyleReader_Color(self);
		*out_color_enum = SLIM_STYLE_ENUM_ANON;
	} else {
		SLIM_ASSERT(*out_color_enum == SLIM_STYLE_ENUM_ANON || *out_color_enum == SLIM_STYLE_ENUM_INVERT);
		if (*out_color_enum == SLIM_STYLE_ENUM_INVERT)
			*out_color_value = TElementStyleReader_Color(self); /* if outline color is not specified and 'invert' is not supported, use color property */
	}
}

slim_int
TElementStyleReader_OutlineStyle(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_OUTLINE_STYLE, &e))
		e = SLIM_STYLE_ENUM_NONE;
	if (e == SLIM_STYLE_ENUM_AUTO)
		e = SLIM_STYLE_ENUM_SOLID;
	return e;
}

slim_int
TElementStyleReader_OutlineWidth(TElementStyleReader *self, slim_fixed_point in_mag)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_OUTLINE_WIDTH, &e, &px, &unit)) {
		px = self->fClass->fCSSParser->fConvertValue.fMedium;
		if (SLIM_FIXED_POINT_NUMER(in_mag) != SLIM_FIXED_POINT_DENOM(in_mag))
			px = slim_www_adjust_coord2(px, SLIM_FIXED_POINT_NUMER(in_mag), SLIM_FIXED_POINT_DENOM(in_mag));
		return px;
	}
	return px;
}

slim_int
TElementStyleReader_OutlineOffset(TElementStyleReader *self)
{
	slim_int e, px, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_OUTLINE_OFFSET, &e, &px, &unit)) {
		return 0;
	}
	return px;
}

slim_int
TElementStyleReader_Visibility(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_VISIBILITY, &e))
		e = self->fClass->fPreference->fVisibility;
	return e;
}

slim_int
TElementStyleReader_TextTransform(TElementStyleReader *self)
{
	slim_int e;
	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_TEXT_TRANSFORM, &e)) {
		e = SLIM_STYLE_ENUM_NONE;
	}
	return e;
}

slim_int
TElementStyleReader_CaptionSide(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_CAPTION_SIDE, &e))
		e = self->fClass->fPreference->fCaptionSide;
	return e;
}

slim_int
TElementStyleReader_TableLayout(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_TABLE_LAYOUT, &e))
		e = self->fClass->fPreference->fTableLayout;
	return e;
}

slim_int
TElementStyleReader_ListStyleType(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_LIST_STYLE_TYPE, &e))
		e = self->fClass->fPreference->fListStyleType;
	return e;
}

slim_int
TElementStyleReader_ListStylePosition(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_LIST_STYLE_POSITION, &e))
		e = SLIM_STYLE_ENUM_OUTSIDE;
	return e;
}

TURLString
TElementStyleReader_ListStyleImage(TElementStyleReader *self)
{
	slim_int e;
	TURLString url;

	if (!TElementStyleReader_EnumOrURL(self, SLIM_STYLE_NAME_LIST_STYLE_IMAGE, &e, &url))
		e = SLIM_STYLE_ENUM_NONE;
	if (e == SLIM_STYLE_ENUM_NONE)
		url = slim_nil;
	return url;
}

void
TElementStyleReader_OverflowXY(TElementStyleReader *self,
							   slim_int *out_overflow_x, slim_int *out_overflow_y)
{
	slim_int ex, ey;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_OVERFLOW_X, &ex))
		ex = SLIM_STYLE_ENUM_VISIBLE;
	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_OVERFLOW_Y, &ey))
		ey = SLIM_STYLE_ENUM_VISIBLE;
	if (ex == SLIM_STYLE_ENUM_VISIBLE && ey != SLIM_STYLE_ENUM_VISIBLE)
		ex = SLIM_STYLE_ENUM_AUTO;
	else if (ex != SLIM_STYLE_ENUM_VISIBLE && ey == SLIM_STYLE_ENUM_VISIBLE)
		ey = SLIM_STYLE_ENUM_AUTO;
	*out_overflow_x = ex;
	*out_overflow_y = ey;
}

slim_int
TElementStyleReader_OverflowStyle(TElementStyleReader *self)
{
	slim_int e, e2;

	if (TElementStyleReader_Enum(self, SLIM_STYLE_NAME_OVERFLOW_STYLE, &e)) {
		if (e != SLIM_STYLE_ENUM_AUTO &&
			!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_MARQUEE_DIRECTION, &e2) &&
			TElementStyleReader_Enum(self, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, &e2)) {
			if (e2 == SLIM_STYLE_ENUM_UP || e2 == SLIM_STYLE_ENUM_DOWN) 
				e = SLIM_STYLE_ENUM_MARQUEE_BLOCK;
			else
				e = SLIM_STYLE_ENUM_MARQUEE_LINE;
		}
	} else {
		if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_DISPLAY, &e)) {
			e = SLIM_STYLE_ENUM_AUTO;
		} else if (e != SLIM_STYLE_ENUM_WAP_MARQUEE) {
			e = SLIM_STYLE_ENUM_AUTO;
		} else if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, &e2)) {
			e = SLIM_STYLE_ENUM_MARQUEE_LINE;
		} else if (e2 == SLIM_STYLE_ENUM_UP || e2 == SLIM_STYLE_ENUM_DOWN) {
			e = SLIM_STYLE_ENUM_MARQUEE_BLOCK;
		} else {
			e = SLIM_STYLE_ENUM_MARQUEE_LINE;
		}
	}
	return e;
}

slim_int
TElementStyleReader_Clear(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_CLEAR, &e))
		e = SLIM_STYLE_ENUM_NONE;
	return e;
}

slim_int
TElementStyleReader_LetterSpacing(TElementStyleReader *self)
{
	slim_int e, n;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_LETTER_SPACING, &e, &n, slim_nil))
		return 0;
	if (e == SLIM_STYLE_ENUM_NORMAL)
		n = 0;
#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING
#else
n = 0;	/* Ugh!: remove this line after rewrite TPageEditor_DrawText() */
#endif
	return n;
}

slim_int
TElementStyleReader_WordSpacing(TElementStyleReader *self)
{
	slim_int e, n;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_WORD_SPACING, &e, &n, slim_nil))
		return 0;
	if (e == SLIM_STYLE_ENUM_NORMAL)
		n = 0;
#ifdef SLIM_CONFIG_CSS_PROPERTY_SPACING
#else
n = 0;	/* Ugh!: remove this line after rewrite TPageEditor_DrawText() */
#endif
	return n;
}

slim_int
TElementStyleReader_BoxSizing(TElementStyleReader *self, slim_int in_initial_enum)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_BOX_SIZING, &e))
		e = in_initial_enum;
	return e;
}

slim_bool
TElementStyleReader_WapAccesskey(TElementStyleReader *self, TFixedString *out_wap_accesskey)
{
	slim_bool ok;
	TStyleTuple *tuple;

	*out_wap_accesskey = slim_nil;

	tuple = TElementStyleReader_FindTuple(self, SLIM_STYLE_NAME_WAP_ACCESSKEY);
	if (tuple == slim_nil)
		return slim_false;

	ok = slim_false;
	switch (tuple->uObject.fType) {
	case SLIM_STYLE_TUPLE_STRING:
		*out_wap_accesskey = tuple->uPointer.u.String;
		ok = slim_true;
		break;
	case SLIM_STYLE_TUPLE_ENUM:
		if (tuple->uEnum.fEnum == SLIM_STYLE_ENUM_NONE)
			ok = slim_true;
		break;
	default:
		break;
	}
	return ok;
}

slim_int
TElementStyleReader_MarqueeStyle(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_MARQUEE_STYLE, &e)) {
		if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_WAP_MARQUEE_STYLE, &e))
			e = SLIM_STYLE_ENUM_SCROLL; /* Ugh!: pref */
	}
	return e;
}

slim_int
TElementStyleReader_MarqueePlayCount(TElementStyleReader *self)
{
	TStyleTuple_Enum *tuple;
	slim_int e, n;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_MARQUEE_PLAY_COUNT, &e, &n, slim_nil)) {
		if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_WAP_MARQUEE_LOOP, &e, &n, slim_nil)) {
			e = SLIM_STYLE_ENUM_ANON;
			n = self->fClass->fPreference->fMarqueePlayCount;
			if (TElementStyleReader_MarqueeStyle(self) != SLIM_STYLE_ENUM_SLIDE) {
				tuple = TElementStyleReader_FindTuple(self, SLIM_STYLE_NAME_OVERFLOW_STYLE);
				if (tuple != slim_nil && ((tuple->fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_MLATTR))
					e = SLIM_STYLE_ENUM_INFINITE;
			}
		}
	}
	if (e == SLIM_STYLE_ENUM_INFINITE)
		n = -1;
	return n;
}

slim_int
TElementStyleReader_MarqueeDirection(TElementStyleReader *self)
{
	slim_int e;

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_MARQUEE_DIRECTION, &e)) {
		if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_WAP_MARQUEE_DIR, &e))
			e = SLIM_STYLE_ENUM_REVERSE;
	}
	if (e == SLIM_STYLE_ENUM_REVERSE || e == SLIM_STYLE_ENUM_FORWARD) {
		if (TElementStyleReader_OverflowStyle(self) == SLIM_STYLE_ENUM_MARQUEE_BLOCK) {
			e = (e == SLIM_STYLE_ENUM_FORWARD) ? SLIM_STYLE_ENUM_DOWN : SLIM_STYLE_ENUM_UP;
		} else if (TElementStyleReader_Direction(self) == SLIM_STYLE_ENUM_RTL) {
			e = (e == SLIM_STYLE_ENUM_FORWARD) ? SLIM_STYLE_ENUM_RTL : SLIM_STYLE_ENUM_LTR;
		} else {
			e = (e == SLIM_STYLE_ENUM_FORWARD) ? SLIM_STYLE_ENUM_LTR : SLIM_STYLE_ENUM_RTL;
		}
	}
	return e;
}

slim_int
TElementStyleReader_MarqueeSpeed(TElementStyleReader *self)
{
	slim_int e, n;
	TBrowserPref *pref;

	pref = TPageDepot_BrowserPref(self->fClass->fCSSParser->fDepot);

	/* scrolldelay? */
	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_MARQUEE_SPEED, &e, &n, slim_nil)) {
		if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_WAP_MARQUEE_SPEED, &e, &n, slim_nil))
			e = SLIM_STYLE_ENUM_NORMAL;
	}

	if (e == SLIM_STYLE_ENUM_FAST)
		n = pref->fWapMarqueeSpeedFast;
	else if (e == SLIM_STYLE_ENUM_SLOW)
		n = pref->fWapMarqueeSpeedSlow;
	else if (e != SLIM_STYLE_ENUM_ANON)
		n = pref->fWapMarqueeSpeedNormal;
	return n;
}

slim_int
TElementStyleReader_MarqueeIncrement(TElementStyleReader *self)
{
	slim_int n;

	if (!TElementStyleReader_Integer(self, SLIM_STYLE_NAME_X_MARQUEE_INCREMENT, &n, slim_nil)) {
		n = self->fClass->fPreference->fMarqueeIncrement;
	}
	return n;
}

void
TElementStyleReader_BorderSpacing(TElementStyleReader *self,
							slim_int *out_h, slim_int *out_v)
{

	if (TElementStyleReader_BorderCollapse(self) == SLIM_STYLE_ENUM_COLLAPSE) {
		*out_h = 0;
		*out_v = 0;
	} else {
		if (!TElementStyleReader_IntegerPair(self, SLIM_STYLE_NAME_BORDER_SPACING, out_h, out_v)) {
			*out_h = 0;
			*out_v = 0;
		}
	}
}

slim_int
TElementStyleReader_TextIndent(TElementStyleReader *self, slim_int *out_unit)
{
	slim_int px, unit;

	if (!TElementStyleReader_Integer(self, SLIM_STYLE_NAME_TEXT_INDENT, &px, &unit)) {
		px = 0;
		unit = SLIM_STYLE_UNIT_PX;
	}
	*out_unit = unit;
	return px;
}

slim_int
TElementStyleReader_EmptyCells(TElementStyleReader *self)
{
	slim_int e;

	if (TElementStyleReader_BorderCollapse(self) == SLIM_STYLE_ENUM_COLLAPSE)
		return SLIM_STYLE_ENUM_SHOW; /* compatibility for IE6 NS7  */

	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_EMPTY_CELLS, &e))
		e = SLIM_STYLE_ENUM_SHOW; /* Ugh!: pref */
	return e;
}

slim_int
TElementStyleReader_Direction(TElementStyleReader *self)
{
	slim_int e;

#ifdef SLIM_CONFIG_USE_RTL
	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_DIRECTION, &e))
		e = self->fClass->fPreference->fDirection;
#else
	e = SLIM_STYLE_ENUM_LTR;
#endif

	return e;
}

slim_int
TElementStyleReader_UnicodeBidi(TElementStyleReader *self)
{
	slim_int e;

#ifdef SLIM_CONFIG_USE_RTL
	if (!TElementStyleReader_Enum(self, SLIM_STYLE_NAME_UNICODE_BIDI, &e))
		e = SLIM_STYLE_ENUM_NORMAL;
#else
	e = SLIM_STYLE_ENUM_NORMAL;
#endif

	return e;
}

TFixedString
TElementStyleReader_Content(TElementStyleReader *self)
{
	TStyleTuple *tuple;

	tuple = TElementStyleReader_FindTuple(self, SLIM_STYLE_NAME_CONTENT);
	if (tuple && tuple->uObject.fType == SLIM_STYLE_TUPLE_STRING)
		return tuple->uPointer.u.String;
	return slim_nil;
}

slim_int
TElementStyleReader_Cursor(TElementStyleReader *self)
{
	TStyleTuple *tuple;

	/* Ugh!: url and hotspot */
	tuple = TElementStyleReader_FindTuple(self, SLIM_STYLE_NAME_CURSOR);
	if (tuple && tuple->uObject.fType == SLIM_STYLE_TUPLE_ENUM)
		return tuple->uEnum.fEnum;
	return SLIM_STYLE_ENUM_AUTO;
}

slim_bool
TElementStyleReader_ClipRectInteger(TElementStyleReader *self, slim_bool *out_auto, slim_int *out_value, slim_int *out_unit)
{
	TStyleTuple_ClipRect *tuple;
	slim_int i;

	tuple = TElementStyleReader_FindTuple(self, SLIM_STYLE_NAME_CLIP);
	if (!tuple || tuple->fEnum == SLIM_STYLE_ENUM_AUTO)
		return slim_false;

	for (i = 0; i < SLIM_STYLE_EDGES; i++) {
		slim_int flag = tuple->fFlags[i];
		out_unit[i] = flag & SLIM_STYLE_UNITMASK;
		out_value[i] = tuple->fEdges[i].uInteger;
		out_auto[i] = (flag & SLIM_STYLE_CLIPRECT_AUTO) ? slim_true : slim_false;
	}
	return slim_true;
}

slim_decimal_fixed_point
TElementStyleReader_Opacity(TElementStyleReader *in_reader)
{
	TStyleTuple_Scalar *tuple;

	tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_OPACITY);
	if (tuple == slim_nil) {
		return SLIM_STYLE_OPACITY_OPAQUE;
	}
	if (tuple->u.Float <= SLIM_DECIMAL_FIXED_POINT(0, 1)) {
		return SLIM_DECIMAL_FIXED_POINT(0, 1);
	}
	if (tuple->u.Float >= SLIM_DECIMAL_FIXED_POINT(1, 1)) {
		return SLIM_DECIMAL_FIXED_POINT(1, 1);
	}
	return tuple->u.Float;
}

/* side effect */

static slim_int
TElementStyle_DetermineEffectX(TElementStyle *self, TElementStyle *in_new,
							   TElementStyleClass *in_class, TStyleEffectInfo *inout_info,
							   slim_int *inout_flag, slim_bool *inout_need_tidy_info, slim_fixed_point in_mag)
{
	TElementStyleReader reader;
	slim_byte *p;
	TStyleTuple new_tuple;
	TStyleTuple_Object *tuple;
	slim_int effect, single_effect;
	slim_int position = SLIM_STYLE_ENUM_STATIC;
	slim_bool disp_none = slim_false;

	effect = SLIM_STYLE_EFFECT_NONE;
	TElementStyleReader_Locate(&reader, self, in_class);
	p = reader.fBuf;
	while (p){
		tuple = (TStyleTuple_Object *)p;
		if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
			break;
		if (cSlim_StyleInfo[tuple->fName].fInfoFlag & SLIM_STYLEINFO_DIMENSION) {
			if (*inout_need_tidy_info) {
				TEditorDimensionInfo_Tidy(&inout_info->fDimensionInfo, in_mag);
				TStyleOutlineEffectInfo_Tidy(&inout_info->fOutlineEffectInfo);
				*inout_need_tidy_info = slim_false;
			}
			TEditorDimensionInfo_ImportFromTuple(&inout_info->fDimensionInfo, (TStyleTuple *)p);
		}
		if (cSlim_StyleInfo[tuple->fName].fInfoFlag & SLIM_STYLEINFO_OUTLINE) {
			if (*inout_need_tidy_info) {
				TEditorDimensionInfo_Tidy(&inout_info->fDimensionInfo, in_mag);
				TStyleOutlineEffectInfo_Tidy(&inout_info->fOutlineEffectInfo);
				*inout_need_tidy_info = slim_false;
			}
			TStyleOutlineEffectInfo_ImportFromTuple(&inout_info->fOutlineEffectInfo, (TStyleTuple *)p);
		}
		if (cSlim_StyleInfo[tuple->fName].fInfoFlag & SLIM_STYLEINFO_NONTRIVIAL_EFFECT) {
			single_effect = SLIM_STYLE_EFFECT_NONE;	/* determine later */
		} else if (cSlim_StyleInfo[tuple->fName].fInfoFlag & SLIM_STYLEINFO_NEED_REPAGEMAKE) {
			single_effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
		} else if (cSlim_StyleInfo[tuple->fName].fInfoFlag & SLIM_STYLEINFO_NEED_REFORMAT) {
			single_effect = SLIM_STYLE_EFFECT_REFORMAT;
		} else {
			single_effect = SLIM_STYLE_EFFECT_REDRAW;
		}
		if (tuple->fName == SLIM_STYLE_NAME_OVERFLOW_X ||
			tuple->fName == SLIM_STYLE_NAME_OVERFLOW_Y) {
			single_effect = TElementStyle_CompareOverflowTuple(in_new, in_class, (TStyleTuple *)tuple);
		} else if (tuple->fName == SLIM_STYLE_NAME_OVERFLOW_STYLE) {
			single_effect = TElementStyle_CompareOverflowStyleTuple(in_new, in_class, (TStyleTuple *)tuple);
		} else if (TElementStyle_CompareTuple(in_new, in_class, (TStyleTuple *)tuple, &new_tuple)) {
			single_effect = SLIM_STYLE_EFFECT_NONE;
			if (tuple->fName == SLIM_STYLE_NAME_DISPLAY) {
				if (tuple->fEnum == SLIM_STYLE_ENUM_NONE)
					disp_none = slim_true;
			} else if (tuple->fName == SLIM_STYLE_NAME_POSITION) {
				position = tuple->fEnum;
			}
		} else {
			if (single_effect == SLIM_STYLE_EFFECT_NONE) {
				SLIM_ASSERT(!*inout_need_tidy_info);
				TStyleEffectInfo_SetChangedFlag(inout_info, tuple);
			}
			if (tuple->fName == SLIM_STYLE_NAME_Z_INDEX) {
				*inout_flag |= SLIM_STYLE_EFFECT_FLAG_ZINDEX;
			} else if (tuple->fName == SLIM_STYLE_NAME_OPACITY) {
				*inout_flag |= SLIM_STYLE_EFFECT_FLAG_OPACITY;
			} else if (tuple->fName == SLIM_STYLE_NAME_CURSOR) {
				single_effect = SLIM_STYLE_EFFECT_NONE;
				*inout_flag |= SLIM_STYLE_EFFECT_FLAG_CURSOR;
			} else if (tuple->fName == SLIM_STYLE_NAME_OUTLINE_COLOR) {
				*inout_flag |= SLIM_STYLE_EFFECT_FLAG_OUTLINE_REDRAW;
			}
		}
		if (single_effect > effect)
			effect = single_effect;
		p += cSlim_Style_TupleSizeTable[tuple->fType];
	}
	TElementStyleReader_Unlocate(&reader);
	if (disp_none) {
		/* Because the behavior of "display:none" is similar to "position:absolute" */
		inout_info->fPosition = SLIM_STYLE_ENUM_ABSOLUTE;
	} else {
		inout_info->fPosition = position;
	}
	return effect;
}

slim_int
TElementStyle_DetermineEffect(TElementStyle *self, TElementStyle *in_new, TElementStyleClass *in_class,
							  slim_bool in_replaced, slim_int *out_flag, slim_fixed_point in_mag)
{
	TStyleEffectInfo info1, info2;
	slim_int effect1, effect2;
	slim_int flag = SLIM_FLAG_NONE;
	slim_bool need_tidy_info1, need_tidy_info2;

	SLIM_ASSERT(in_new != slim_nil);
	*out_flag = SLIM_FLAG_NONE;

	need_tidy_info1 = slim_true;
	info1.fFlag = SLIM_FLAG_NONE;
	effect1 = TElementStyle_DetermineEffectX(self, in_new, in_class, &info1, &flag, &need_tidy_info1, in_mag);
	if (effect1 == SLIM_STYLE_EFFECT_REPAGEMAKE)
		return effect1;

	need_tidy_info2 = slim_true;
	info2.fFlag = SLIM_FLAG_NONE;
	effect2 = TElementStyle_DetermineEffectX(in_new, self, in_class, &info2, &flag, &need_tidy_info2, in_mag);
	if (effect1 < effect2)
		effect1 = effect2;
	if (effect1 == SLIM_STYLE_EFFECT_REPAGEMAKE)
		return effect1;
	if (effect1 >= SLIM_STYLE_EFFECT_REFORMAT)	/* TStyleEffectInfo_DetermineEffect() does not resturn REPAGEMAKE */
		goto finish;

	if ((info1.fFlag | info2.fFlag) != SLIM_FLAG_NONE) {
		if (need_tidy_info1) {
			TEditorDimensionInfo_Tidy(&info1.fDimensionInfo, in_mag);
			TStyleOutlineEffectInfo_Tidy(&info1.fOutlineEffectInfo);
		}
		if (need_tidy_info2) {
			TEditorDimensionInfo_Tidy(&info2.fDimensionInfo, in_mag);
			TStyleOutlineEffectInfo_Tidy(&info2.fOutlineEffectInfo);
		}
		effect2 = TStyleEffectInfo_DetermineEffect(&info1, &info2, in_replaced, in_class, &flag);
		if (effect1 < effect2)
			effect1 = effect2;
	}
finish:
	if (effect1 < SLIM_STYLE_EFFECT_REPAGEMAKE)
		*out_flag |= flag;
	return effect1;
}

static slim_bool
TElementStyle_IsContain(TElementStyle *self, TElementStyle *in_new, TElementStyleClass *in_class)
{
	TElementStyleReader reader;
	slim_byte *p;
	TStyleTuple new_tuple;
	TStyleTuple_Object *tuple;
	slim_bool result = slim_true;

	TElementStyleReader_Locate(&reader, self, in_class);
	p = reader.fBuf;
	while (p){
		tuple = (TStyleTuple_Object *)p;
		if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
			break;
		/* value check, if necessary */
		if (in_new && tuple->fName != SLIM_STYLE_NAME_X_TEXT_STATE
			&& !TElementStyle_CompareTuple(in_new, in_class, (TStyleTuple *)tuple, &new_tuple)) {
			result = slim_false;
			break;
		}
		p += cSlim_Style_TupleSizeTable[tuple->fType];
	}
	TElementStyleReader_Unlocate(&reader);
	return result;
}

slim_bool
TElementStyle_IsEqual(TElementStyle *self, TElementStyle *in_new, TElementStyleClass *in_class)
{
	return (TElementStyle_IsContain(self, in_new, in_class) && TElementStyle_IsContain(in_new, self, in_class));
}

/* for DOM-CSS */
void
TElementStyle_ReadTuple(TElementStyle *self, TElementStyleClass *in_class, TStyleTuple *inout_tuple)
{
	TElementStyleReader reader;
	TStyleTuple *tuple;
	slim_int name;
	
	name = inout_tuple->uObject.fName;
	TStyleTuple_Tidy(inout_tuple);
	inout_tuple->uObject.fName = (slim_byte)name;
	TElementStyleReader_Locate(&reader, self, in_class);
	tuple = TElementStyleReader_FindTuple(&reader, name);
	if (tuple == slim_nil) {
		inout_tuple->uObject.fEnum = SLIM_STYLE_ENUM_UNDEFINED;
	} else {
		slim_memcpy(inout_tuple, tuple, cSlim_Style_TupleSizeTable[tuple->uObject.fType]);
	}
	TElementStyleReader_Unlocate(&reader);
}

void
TStyleTuple_Tidy(TStyleTuple *self)
{
	self->uObject.fName = SLIM_STYLE_NAME_ANON;
	self->uObject.fEnum = SLIM_STYLE_ENUM_ANON;
	self->uObject.fType = 0;
	self->uObject.fFlag = 0;
}
