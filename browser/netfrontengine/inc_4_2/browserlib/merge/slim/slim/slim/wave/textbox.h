/*
	textbox.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_TEXTBOX_H
#define SLIM_TEXTBOX_H

#ifndef SLIM_BASE_H
#include <slim/basis/base.h>
#endif
#ifndef SLIM_GUIBASE_H
#include <slim/basis/guibase.h>
#endif

SLIM_BEGIN_C_LINKAGE


struct iTTextBox_;
typedef struct iTTextBox_ iTTextBox;
typedef iTTextBox **TTextBox;

struct iTTextBoxArea_;
typedef struct iTTextBoxArea_ iTTextBoxArea;
typedef iTTextBoxArea **TTextBoxArea;

struct iTTextBoxField_;
typedef struct iTTextBoxField_ iTTextBoxField;
typedef iTTextBoxField **TTextBoxField;

#ifndef SLIM_WAVE_H
struct TEvent_;
#endif

/*
 * TextBox
 */
enum {
	SLIM_TEXTBOX_TYPE_SUPER = 0,
	SLIM_TEXTBOX_TYPE_AREA,
	SLIM_TEXTBOX_TYPE_FIELD
};

#define SLIM_TEXTBOX_FLAG_SHOWING		0x0001
#define SLIM_TEXTBOX_FLAG_READONLY		0x0002
#define SLIM_TEXTBOX_FLAG_IGNORE_ENTER	0x0004
#define SLIM_TEXTBOX_FLAG_AUTOCROP		0x0008
/* TextArea Flag */
#define SLIM_TEXTAREA_FLAG_NEEDRECALCLINES	0x0100

enum {
	SLIM_TEXTBOX_ST_NONE = 0, /* dummy */

	SLIM_TEXTBOX_ST_ERR_MASK = 0x8000, /* ERROR MASK */
	SLIM_TEXTBOX_ST_ERR_LIMIT,
	SLIM_TEXTBOX_ST_ERR_LIMIT_LINE,
	SLIM_TEXTBOX_ST_ERR_MEMORY
};

enum {
	SLIM_TEXTBOX_DIRECTION_LEFT = 0,
	SLIM_TEXTBOX_DIRECTION_RIGHT
};

#define SLIM_TEXTBOX_ATTR_DEFAULT		SLIM_STRING_ATTRIBUTE_DEFAULT
#define SLIM_TEXTBOX_ATTR_ANON			SLIM_STRING_ATTRIBUTE_ANON
#define SLIM_TEXTBOX_ATTR_STYLE_MASK	SLIM_STRING_ATTRIBUTE_STYLE_MASK
#define SLIM_TEXTBOX_ATTR_COLOR_MASK	SLIM_STRING_ATTRIBUTE_COLOR_MASK
#define SLIM_TEXTBOX_ATTR_NOMASK		SLIM_STRING_ATTRIBUTE_NOMASK
#define SLIM_TEXTBOX_ATTR_ALLMASK		SLIM_STRING_ATTRIBUTE_ANON

#define SLIM_TEXTBOX_ATTR_STYLE_NONE		SLIM_STRING_ATTRIBUTE_STYLE_NONE
#define SLIM_TEXTBOX_ATTR_STYLE_UNDERLINE	SLIM_STRING_ATTRIBUTE_STYLE_UNDERLINE
#define SLIM_TEXTBOX_ATTR_STYLE_STRIKEOUT	SLIM_STRING_ATTRIBUTE_STYLE_STRIKEOUT
#define SLIM_TEXTBOX_ATTR_STYLE_BOLD		SLIM_STRING_ATTRIBUTE_STYLE_BOLD
#define SLIM_TEXTBOX_ATTR_STYLE_ITALIC		SLIM_STRING_ATTRIBUTE_STYLE_ITALIC

#define SLIM_TEXTBOX_ATTR(color, style)	SLIM_STRING_ATTRIBUTE(color, style)
#define	SLIM_TEXTBOX_ATTR_STYLE(a)		SLIM_STRING_ATTRIBUTE_STYLE(a)
#define	SLIM_TEXTBOX_ATTR_COLOR(a)		SLIM_STRING_ATTRIBUTE_COLOR(a)

/* basic */
typedef TAttributedStringAttr TTextBoxAttr;

struct TTextBoxVFT_ {
	/* virtual functions */
	slim_bool (*fConstructor)(iTTextBox *iself);
	void (*fDestructor)(iTTextBox *iself);

	void (*fSetSS) (iTTextBox *iself, slim_char *in_s, slim_int in_len);
	slim_bool (*fInsertSS) (iTTextBox *iself, slim_int in_pos, slim_char *in_str, slim_int in_len);
	slim_bool (*fInsertAS) (iTTextBox *iself, slim_int in_pos, TAttributedString *in_str);
	void (*fDeleteChars)(iTTextBox *iself, slim_int in_pos, slim_int in_len);

	void (*fSetWH) (iTTextBox *iself, slim_int in_width, slim_int in_height);
	void (*fResize) (iTTextBox *iself, slim_int in_width, slim_int in_height);

	void (*fShow) (iTTextBox *iself);
	void (*fHide) (iTTextBox *iself);

	slim_int (*fCaretPos) (iTTextBox *iself);
	slim_int (*fXY2Pos) (iTTextBox *iself, slim_int in_x, slim_int in_y);
	void (*fSetCaretPos) (iTTextBox *iself, slim_int in_pos);
	slim_bool (*fMoveCaret) (iTTextBox *iself, slim_int in_dir);
	slim_int (*fSeekCaretPos) (iTTextBox *iself, slim_int in_dir);

	slim_bool (*fDoScroll)(iTTextBox *iself, slim_int in_dx, slim_int in_dy);
	slim_bool (*fSetScrollPos)(iTTextBox *iself, slim_int in_x, slim_int in_y);
	slim_int (*fPageSize)(iTTextBox *iself);

	slim_int (*fNextCaretPos) (iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int in_pos);
	slim_int (*fNextLFPos) (iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int in_pos);
	
	/* event handlers */
	slim_bool (*fEvPaint) (iTTextBox *iself, struct TEvent_ *in_ev, slim_opaque in_g);
	slim_bool (*fEvKeyDown) (iTTextBox *iself, struct TEvent_ *in_ev);
};
typedef struct TTextBoxVFT_ TTextBoxVFT;

struct TTextBoxCBT_ {
	/* call backs */
	slim_bool (*fSendEvent)(iTTextBox *iself, struct TEvent_ *in_ev);
	slim_int (*fNotify)(iTTextBox *iself, slim_int in_status, slim_opaque in_arg);

	/* Screeon control */
	slim_int (*fDrawSS)(iTTextBox *iself, slim_opaque in_g, slim_int in_x, slim_int in_y, slim_char *in_s, slim_int in_len, TTextBoxAttr in_attr, slim_bool selected);
	slim_int (*fWidthEachChars)(iTTextBox *iself, slim_char *in_s, slim_int in_len, slim_int *out_array);

	void (*fCaretRect)(iTTextBox *iself, TRect *in_rect, slim_char *in_s, TRect *out_rect);
	void (*fDrawCaret)(iTTextBox *iself, slim_opaque in_g, TRect *in_rect, slim_char *in_s);
	void (*fFillBG)(iTTextBox *iself, slim_opaque in_g, TRect *in_rect, slim_bool in_is_caret_line);
	void (*fInvalRect)(iTTextBox *iself, TRect *in_rect);
	void (*fVisibleRect)(iTTextBox *iself, slim_opaque in_g, TRect *out_rect);

	void (*fSetVScrollbar)(iTTextBox *iself, slim_int in_length, slim_int in_pos, slim_int in_size);
};
typedef struct TTextBoxCBT_ TTextBoxCBT;

struct TTextBoxClass_ {
#ifdef SLIM_CONFIG_DEBUG
	slim_char *fClassId;
#endif
	slim_int fType;
	slim_int fObjSize;
	TTextBoxVFT fVFT;
};
typedef struct TTextBoxClass_ TTextBoxClass;

struct iTTextBox_ {
	TTextBoxClass *fClass;
	TTextBoxCBT *fCBT;

	slim_int fFlag;
	TAttributedString fAString;
	TAttributedString fPasswordAString;
	TTextBoxAttr fCurrentAttr;
	slim_int fCharSet;

	slim_int fWidth;
	slim_int fHeight;

	slim_opaque fWnd; 
	TFontMetrics fFontMetrics;

	slim_int fLimitLength;
	slim_int fEchoChar;

	slim_int fSelectionStart;
	slim_int fSelectionLength;
	slim_int fSelectionDirection;
};

/*
 * TSM
 */

struct TTextBoxTSM_CBT_ {
	/* call backs */
	slim_bool (*fOn)(TTextBox in_tbox);
	slim_bool (*fOff)(void);

	slim_bool (*fKeyDown)(struct TEvent_ *in_ev);
	slim_bool (*fMouseDown)(struct TEvent_ *in_ev);
};
typedef struct TTextBoxTSM_CBT_ TTextBoxTSM_CBT;

SLIM_END_C_LINKAGE
#endif
