/*
	plstyle.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PLATE_PLSTYLE_H
#define SLIM_PLATE_PLSTYLE_H

/* -- style (compo dependent) */

/* 
 * If you fix this structure, you have to fix slim\util\plate\pwsstyle\conv\writer.c, 
 * slim\util\plate\pwsstyle\conv\parser\parser.c and slim\libplate\plstyle.c and slim\util\plate\pwsstyle\include\pwsstyle.h too.
 * And copy slim\libplate\plstyle.c to slim\util\plate\pwsstyle\loader\plstyle.c.
*/

struct TPLButtonStyle_ {
	TColor fTextShadowColor; /* not support */
	TColor fDisabledTextColor;
	TColor fDisabledTextShadowColor;
	TColor fSelectedTextColor;
	TColor fFocusedTextColor;
};
typedef struct TPLButtonStyle_ TPLButtonStyle;

struct TPLListStyle_ {
	slim_int fScrollBarWidth;
	slim_int fScrollBarKnobMinSize;
	TColor fDisabledBackgroundColor;
	TColor fSelectedBackgroundColor;
	TColor fFocusedBackgroundColor;
	TColor fSelectedFocusedBackgroundColor;
	TColor fDisabledFocusedBackgroundColor;
	TColor fDisabledSelectedBackgroundColor;
	TColor fDisabledFocusedSelectedBackgroundColor;
	TColor fDisabledTextColor;
	TColor fSelectedTextColor;
	TColor fFocusedTextColor;
	TColor fSelectedFocusedTextColor;
	TColor fDisabledFocusedTextColor;
	TColor fDisabledSelectedTextColor;
	TColor fDisabledFocusedSelectedTextColor;
};
typedef struct TPLListStyle_ TPLListStyle;

struct TPLChoiceStyle_ {
	slim_int fButtonWidth;

	TColor fDisabledBackgroundColor;
	TColor fFocusedBackgroundColor;
	TColor fDisabledTextColor;
	TColor fFocusedTextColor;

	struct {
		TPLListStyle fStyle;
		TColor fForegroundColor;
		TColor fBackgroundColor;
		slim_int fInternalMargin[SLIM_STYLE_EDGES];
		slim_int fBorder[SLIM_STYLE_EDGES];
		slim_int fPadding[SLIM_STYLE_EDGES];
		slim_int fBorderStyle[SLIM_STYLE_EDGES];
		TColor fBorderColor[SLIM_STYLE_EDGES];
	} fDropDownList;
};
typedef struct TPLChoiceStyle_ TPLChoiceStyle;
 
struct TPLTextStyle_ {
	slim_int fScrollBarWidth;
	slim_int fScrollBarKnobMinSize;
	TColor fDisabledTextColor;
	TColor fSelectedTextColor;
	TColor fFocusedTextColor;
	TColor fReverseTextColor;		 /* not support */
	TColor fFocusedReverseTextColor; /* not support */
	TColor fCaretColor;				 /* not support */
	TColor fFocusedCaretColor;		 /* not support */
	TColor fReverseBackgroundColor;	 /* not support */
	TColor fFocusedBackgroundColor;
	TColor fFocusedReverseBackgroundColor; /* not support */
};
typedef struct TPLTextStyle_ TPLTextStyle;

struct TPLScrollBarColors_ {
	TColor fBorderColor;
	TColor fBaseColor;
	TColor fFaceColor;
	TColor fShadowColor;
	TColor fDarkShadowColor;
	TColor fHighLightColor;
	TColor f3DLightColor;
	TColor fArrowColor;
	TColor fTrackColor;			/* == ShaftColor(wave) */
	TColor fCrossAreaColor;
	TColor fSeparatorColor;		/* not support */
};
typedef struct TPLScrollBarColors_ TPLScrollBarColors;

struct TPLScrollBarStyle_ {
	slim_int fSeparatorWidth;	/* not support: this like cross area border (top & left) */
	slim_int fButtonBorder;		/* not support */
	slim_int fKnobBorder;		/* not support */
	slim_int fWidth;			/* scrollbar-width */
	slim_int fKnobMinSize;
	slim_bool fShowButton;
	TPLScrollBarColors fColors;
};
typedef struct TPLScrollBarStyle_ TPLScrollBarStyle;

struct TPLCheckRadioStyle_ {
	slim_int fPadding;			/* only radio */
	slim_int fSizeMax;
};
typedef struct TPLCheckRadioStyle_ TPLCheckRadioStyle;

struct TPLCheckRadioStyles_ {
	struct {
		/* check/radio common element */
		slim_int fInternalMargin[SLIM_STYLE_EDGES];
		slim_int fBorder[SLIM_STYLE_EDGES];
		slim_int fPadding[SLIM_STYLE_EDGES];
		TPLCheckRadioStyle fStyle;
	} fCheck, fRadio;
};
typedef struct TPLCheckRadioStyles_ TPLCheckRadioStyles;

struct TPLBorderStyle_ {
	TColor fHighLightColor;
	TColor fShadowColor;
	TColor fDarkShadowColor;
};
typedef struct TPLBorderStyle_ TPLBorderStyle;

struct TPLPaneStyle_ {
	slim_int fScrollBarWidth;
	slim_int fScrollBarKnobMinSize;
};
typedef struct TPLPaneStyle_ TPLPaneStyle;

struct TPLProgStyle_ {
	TColor fProgColor;
	TColor fDefalutBackgroundColor;
	TColor fBackgroundColor;
};
typedef struct TPLProgStyle_ TPLProgStyle;

/* 
 * If you fix this structure, you have to fix slim\util\plate\pwsstyle\conv\writer.c, 
 * slim\util\plate\pwsstyle\conv\parser\parser.c and slim\libplate\plstyle.c and slim\util\plate\pwsstyle\include\pwsstyle.h too.
 * And copy slim\libplate\plstyle.c to slim\util\plate\pwsstyle\loader\plstyle.c.
*/

struct TPLStyle_ {
	TColor fForegroundColor;
	TColor fBackgroundColor;
	slim_int fInternalMargin[SLIM_STYLE_EDGES];
	slim_int fBorder[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	TColor fBorderColor[SLIM_STYLE_EDGES];
	union {
		TPLButtonStyle fButton;
		TPLCheckRadioStyles fCheckRadio;
		TPLListStyle fList;
		TPLChoiceStyle fChoice; /* it keeps Combo style */
		TPLTextStyle fText;
		TPLScrollBarStyle fScrollBar;
		TPLBorderStyle fBorder;
		TPLPaneStyle fPane;
		TPLProgStyle fProg;
	} u;
};


/* -- style binary signatures */
#define PWSSTYLE_SIGNATURE0 ('P')
#define PWSSTYLE_SIGNATURE1 ('W')
#define PWSSTYLE_SIGNATURE2 ('S')
#define PWSSTYLE_SIGNATURE3 ('S')
#define PWSSTYLE_VERSION (0x00000102)


#endif
