/*
	slim_textbox_area.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwave.h>

/* Macros */

typedef TSpecList TTextBoxLineList;
typedef TListVisit TTextBoxLineListVisit;

#define TextBox_LineListInitialize(list) (TSpecList_Initialize((list), sizeof(TTextBoxLine)))
#define TextBox_LineListFinalize(list) { TSpecList_Finalize((list)); }
#define TextBox_LineListMakeEmpty(list) { TSpecList_MakeEmpty((list)); }
#define TextBox_LineListIsEmpty(list) (TSpecList_IsEmpty((list)))
#define TextBox_LineListLength(list) (TSpecList_Length((list)))
#define TextBox_LineListFirst(list) (TSpecList_First((list)))
#define TextBox_LineListNth(list, n) (TSpecList_Nth((list), (n)))
#define TextBox_LineListNext(list, pix) (TSpecList_Next((list), (pix)))
#define TextBox_LineListLockItem(list, pix) ((TTextBoxLine *)(TSpecList_LockItem((list), (pix))))
#define TextBox_LineListUnlockItem(list, pix) (TSpecList_UnlockItem((list), (pix)))
#define TextBox_LineListLocateItem(list, pix) ((TTextBoxLine *)(TSpecList_LocateItem((list), (pix))))
#define TextBox_LineListUnlocateItem(list, pix) (TSpecList_UnlocateItem((list), (pix)))
#define TextBox_LineListGetItem(list, pix, out_item) (TSpecList_GetItem((list), (pix), (out_item)))
#define TextBox_LineListSetItem(list, pix, in_item) (TSpecList_SetItem((list), (pix), (in_item)))
#define TextBox_LineListPrepend(list, item) (TSpecList_Prepend((list), (item)))
#define TextBox_LineListInsertBefore(list, pix, item) (TSpecList_InsertBefore((list), (pix), (item)))
#define TextBox_LineListInsertAfter(list, pix, item) (TSpecList_InsertAfter((list), (pix), (item)))
#define TextBox_LineListAppend(list, item) (TSpecList_Append((list), (item)))
#define TextBox_LineListRemove(list, pix) (TSpecList_Remove((list), (pix)))
#define TextBox_LineListBeginVisit(list, pix, visit) (TSpecList_BeginVisit((list), (pix), (visit)))
#define TextBox_LineListEndVisit(list, visit) (TSpecList_EndVisit((list), (visit)))
#define TextBox_LineListVisitAt(list, pix, visit) ((TTextBoxLine *)(TSpecList_VisitAt((list), (pix), (visit))))
#define TextBox_LineListVisitFirst(list, visit) ((TTextBoxLine *)(TSpecList_VisitFirst((list), (visit))))
#define TextBox_LineListVisitNext(list, visit) ((TTextBoxLine *)(TSpecList_VisitNext((list), (visit))))

/* Constant */

#define SUPER(iself)	(&((iself)->fSuper))

/* Class definision */

SLIM_PRIVATE slim_bool iTTextBoxArea_Constructor(iTTextBox *iself);
SLIM_PRIVATE void iTTextBoxArea_Destructor(iTTextBox *iself);
SLIM_PRIVATE void iTTextBoxArea_SetSS(iTTextBox *iself, slim_char *in_s, slim_int in_len);
SLIM_PRIVATE slim_bool iTTextBoxArea_InsertSS(iTTextBox *iself, slim_int in_pos, slim_char *in_str, slim_int in_len);
SLIM_PRIVATE slim_bool iTTextBoxArea_InsertAS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as);
SLIM_PRIVATE void iTTextBoxArea_DeleteChars(iTTextBox *iself, slim_int in_pos, slim_int in_len);
SLIM_PRIVATE void iTTextBoxArea_Resize(iTTextBox *iself, slim_int in_width, slim_int in_height);
SLIM_PRIVATE void iTTextBoxArea_Show(iTTextBox *iself);
SLIM_PRIVATE slim_int iTTextBoxArea_CaretPos(iTTextBox *iself);
SLIM_PRIVATE slim_int iTTextBoxArea_XY2Pos(iTTextBox *iself, slim_int in_x, slim_int in_y);
SLIM_PRIVATE void iTTextBoxArea_SetCaretPos(iTTextBox *iself, slim_int in_pos);
SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaret(iTTextBox *iself, slim_int in_dir);
SLIM_PRIVATE slim_int iTTextBoxArea_SeekCaretPos(iTTextBox *o, slim_int in_dir);
SLIM_PRIVATE slim_bool iTTextBoxArea_DoScroll(iTTextBox *iself, slim_int in_dx, slim_int in_dy);
SLIM_PRIVATE slim_bool iTTextBoxArea_SetScrollPos(iTTextBox *iself, slim_int in_x, slim_int in_y);
SLIM_PRIVATE slim_int iTTextBoxArea_PageSize(iTTextBox *iself);
SLIM_PRIVATE slim_bool iTTextBoxArea_EvPaint(iTTextBox *iself, struct TEvent_ *in_event, slim_opaque in_g);
SLIM_PRIVATE slim_bool iTTextBoxArea_EvKeyDown(iTTextBox *iself, struct TEvent_ *in_event);

struct TTextBoxLine_ {
	slim_int fStartPos;
	slim_int fLineLen;
	slim_int fFlag;
};
typedef struct TTextBoxLine_ TTextBoxLine;

#define LINEFLAG_NON		0
#define LINEFLAG_CONTINUE	1
#define LINEFLAG_HAVELF		(1 << 1)

struct iTTextBoxArea_ {
	iTTextBox fSuper;

	slim_int fColumnOfCaret;
	slim_int fColumnOfTop;
	slim_int fMinHStep;

	slim_int fLineOfTop;
	slim_int fLineOfCaret;
	slim_int fPrevXpixOfCaret;
	slim_int fLineSkip;

	TTextBoxLineList fLines;

	slim_int fLimitLines;
};


SLIM_ROM TTextBoxClass cSlim_TextBox_Class_Area = {
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("BASE_AREA"),
#endif
	SLIM_TEXTBOX_TYPE_AREA,
	sizeof(iTTextBoxArea),
	{
		iTTextBoxArea_Constructor,	/* Constructor */
		iTTextBoxArea_Destructor,	/* Destructor */

		iTTextBoxArea_SetSS,		/* fSetSS */
		iTTextBoxArea_InsertSS,		/* fInsertSS */
		iTTextBoxArea_InsertAS,		/* fInsertAS */
		iTTextBoxArea_DeleteChars,	/* fDeleteChars */

		iTTextBoxSuper_SetWH,		/* fSetWH */
		iTTextBoxArea_Resize,		/* fResize */

		iTTextBoxArea_Show,			/* fShow */
		iTTextBoxSuper_Hide,		/* fHide */

		iTTextBoxArea_CaretPos,		/* fCaretPos */
		iTTextBoxArea_XY2Pos,		/* fXY2Pos */
		iTTextBoxArea_SetCaretPos,	/* fSetCaretPos */
		iTTextBoxArea_MoveCaret,	/* fMoveCaret */
		iTTextBoxArea_SeekCaretPos,	/* fSeekCaretPos */

		iTTextBoxArea_DoScroll,		/* fDoScroll */
		iTTextBoxArea_SetScrollPos,	/* fSetScrollPos */
		iTTextBoxArea_PageSize,		/* fPageSize */

		iTTextBoxSuper_NextCaretPos,/* fNextCaretPos */ 
		iTTextBoxSuper_NextLFPos,	/* fNextLFPos */ 

		iTTextBoxArea_EvPaint,		/* fEvPaint */
		iTTextBoxArea_EvKeyDown		/* fEvKeyDown */
	}
};

/* utility functions */

SLIM_PRIVATE slim_bool iTTextBoxArea_GetNthTTextBoxLine(iTTextBoxArea*iself, slim_int line, TTextBoxLine *out_line);

SLIM_PRIVATE slim_int iTTextBoxArea_LineFlag(iTTextBoxArea*iself, slim_int line);

SLIM_PRIVATE void iTTextBoxArea_RecalcLines(iTTextBoxArea*iself, slim_int in_hint_pos, slim_int in_hint_len);
SLIM_PRIVATE slim_bool iTTextBoxArea_SetCaretXY(iTTextBoxArea*iself, slim_int in_x, slim_int in_y);

SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaretLeft(iTTextBoxArea*iself, slim_bool in_indeed);
SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaretRight(iTTextBoxArea*iself, slim_bool in_indeed);
SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaretUp(iTTextBoxArea*iself, slim_bool in_indeed);
SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaretDown(iTTextBoxArea*iself, slim_bool in_indeed);
SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaretPageUp(iTTextBoxArea*iself, slim_bool in_indeed);
SLIM_PRIVATE slim_bool iTTextBoxArea_MoveCaretPageDown(iTTextBoxArea*iself, slim_bool in_indeed);

SLIM_PRIVATE slim_int iTTextBoxArea_Xpix2CaretPos(iTTextBoxArea*iself, slim_char *in_s, slim_int in_len, slim_int in_x);

SLIM_PRIVATE void iTTextBoxArea_SetVScrollbar(iTTextBoxArea*iself);
SLIM_PRIVATE void iTTextBoxArea_CaretRect(iTTextBoxArea*iself, TRect *out_rect);

slim_int iTTextBoxArea_NumOfLine(iTTextBoxArea*iself);
SLIM_PRIVATE slim_int iTTextBoxArea_MaxLines(iTTextBoxArea*iself);

SLIM_PRIVATE void iTTextBoxArea_InvalLine(iTTextBoxArea*iself, slim_int in_line, slim_bool in_cont);

SLIM_PRIVATE void iTTextBoxArea_RecalcTopOfLine(iTTextBoxArea*iself);
SLIM_PRIVATE slim_bool iTTextBoxArea_RecalcXpixOfCaret(iTTextBoxArea*iself);


/* Method implementation */

SLIM_PRIVATE slim_bool
iTTextBoxArea_Constructor(iTTextBox *o)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	SLIM_ENTER(iTTextArea_Constructor);

	return TextBox_LineListInitialize(&(iself)->fLines);
}

SLIM_PRIVATE void
iTTextBoxArea_Destructor(iTTextBox *o)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	SLIM_ENTER(iTTextArea_Destructor);

	TextBox_LineListFinalize(&(iself)->fLines);
}

SLIM_PRIVATE void
iTTextBoxArea_SetSS(iTTextBox *o, slim_char *in_s, slim_int in_len)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	SLIM_ENTER(iTTextBoxArea_SetSS);

	iTTextBoxSuper_SetSS(SUPER(iself), in_s, in_len);

	if (!iTTextBox_IsShowing(SUPER(iself))) {
		SUPER(iself)->fFlag |= SLIM_TEXTAREA_FLAG_NEEDRECALCLINES;
		return;
	}
	iTTextBoxArea_RecalcLines(iself, 0, 0);
	iTTextBoxArea_SetVScrollbar(iself);
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_InsertSS(iTTextBox *o, slim_int in_pos, slim_char *in_str, slim_int in_len)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int ret;
	SLIM_ENTER(iTTextBoxArea_InsertSS);

	ret = iTTextBoxSuper_InsertSS(o, in_pos, in_str, in_len);
	if (ret > 0) {
		iTTextBoxArea_RecalcLines(iself, in_pos, ret);
		iTTextBox_SetCaretPos(iself, in_pos + ret);
		iTTextBox_SetSelectedRange(o, in_pos + ret, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		return slim_true;
	}
	return slim_false;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_InsertAS(iTTextBox *o, slim_int in_pos, TAttributedString *in_as)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int ret;
	SLIM_ENTER(iTTextBoxArea_InsertSS);

	ret = iTTextBoxSuper_InsertAS(o, in_pos, in_as);
	if (ret > 0) {
		iTTextBoxArea_RecalcLines(iself, in_pos, ret);
		iTTextBox_SetCaretPos(iself, in_pos + ret);
		iTTextBox_SetSelectedRange(o, in_pos + ret, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		return slim_true;
	}
	return slim_false;
}

SLIM_PRIVATE void
iTTextBoxArea_DeleteChars(iTTextBox *o, slim_int in_pos, slim_int in_len)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	SLIM_ENTER(iTTextBoxArea_DeleteChars);

	iTTextBoxSuper_DeleteChars(o, in_pos, in_len);
	iTTextBoxArea_RecalcLines(iself, in_pos, -in_len);
}

SLIM_PRIVATE void
iTTextBoxArea_Resize(iTTextBox *o, slim_int in_width, slim_int in_height)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int pos;
	slim_int old_width;
	SLIM_ENTER(iTTextBoxArea_Resize);

	old_width = SUPER(iself)->fWidth;
	iTTextBoxSuper_Resize(o, in_width, in_height);

	if( in_width == old_width ){
		return;
	}

	if (!iTTextBox_IsShowing(SUPER(iself))){
		SUPER(iself)->fFlag |= SLIM_TEXTAREA_FLAG_NEEDRECALCLINES;
		return;
	}
	pos = iTTextBox_CaretPos(iself);
	iTTextBoxArea_RecalcLines(iself, 0, 0);
	iTTextBox_SetCaretPos(iself, pos);

	iTTextBoxArea_SetVScrollbar(iself);
	iTTextBox_InvalAll(iself);
}

SLIM_PRIVATE void
iTTextBoxArea_Show(iTTextBox *o)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_bool need_recalc;
	slim_int pos;

	SLIM_ENTER(iTTextBoxArea_Show);

	if (!iTTextBox_IsShowing(iself)){
		need_recalc = SUPER(iself)->fFlag & SLIM_TEXTAREA_FLAG_NEEDRECALCLINES;
		if (need_recalc) {
			pos = iTTextBox_CaretPos(iself);
			iTTextBoxArea_RecalcLines(iself, 0, 0);
			iTTextBox_SetCaretPos(iself, pos);
		}
		iTTextBox_InvalAll(iself);
		iTTextBoxSuper_Show(SUPER(iself));
		if (need_recalc){
			iTTextBoxArea_SetVScrollbar(iself);
		}
	}
}

SLIM_PRIVATE slim_int
iTTextBoxArea_CaretPos(iTTextBox *o)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	TTextBoxLine line;
	SLIM_ENTER(TTextBoxArea_CharetPos);

	if ((iTTextBoxArea_NumOfLine(iself) == 0) || (iself->fLineOfCaret == 0)) {
		return iself->fColumnOfCaret;
	}

	iTTextBoxArea_GetNthTTextBoxLine(iself, iself->fLineOfCaret, &line);
	return line.fStartPos + iself->fColumnOfCaret;
}

SLIM_PRIVATE slim_int
iTTextBoxArea_XY2Pos(iTTextBox *o, slim_int in_x, slim_int in_y)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	TTextBoxLine line;
	slim_char *string;
	slim_int line_pos, column_pos;
	slim_int head,old_i,new_i,i;
	slim_int *array, array_size;

	SLIM_ENTER(TTextBoxArea_XY2Pos);

	line_pos = iself->fLineOfTop + in_y / (SUPER(iself)->fFontMetrics.fHeight + iself->fLineSkip);

	if (!iTTextBoxArea_GetNthTTextBoxLine(iself, line_pos, &line)) {
		return -1;
	}
	iTTextBoxArea_GetNthTTextBoxLine(iself, line_pos, &line);
	string = TAttributedString_Lock(&(SUPER(iself)->fAString));
	head = line.fStartPos;
	array = iTTextBox_NewWidthEachChars(iself, &string[head], line.fLineLen, &array_size);
	if (array == slim_nil) {
		TAttributedString_Unlock(&(SUPER(iself)->fAString));
		return 0;
	}

	i = 0;
	while (i < line.fLineLen) {
		old_i = i;
		new_i = iTTextBox_NextCaretPos(iself, &string[head] , line.fLineLen, i);
		if (new_i > array_size || in_x < array[new_i]) {
			column_pos = old_i;
			break;
		}
		i = new_i;
	}
	if (i >= line.fLineLen) {
		if (line.fFlag & LINEFLAG_CONTINUE) {
			column_pos = old_i;
		} else {
			column_pos = line.fLineLen;
		}
	}
	iTTextBox_DeleteWidthEachChars(iself, array);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	return line.fStartPos + column_pos;
}

SLIM_PRIVATE void
iTTextBoxArea_SetCaretPos(iTTextBox *o, slim_int in_pos)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int l;
	slim_int new_x, new_y;
	TTextBoxLineList *list;
	TTextBoxLineListVisit visit;
	TTextBoxLine *linep;

	SLIM_ENTER(TTextBoxArea_SetCaretPos);

	if (iTTextBoxArea_NumOfLine(iself) == 0) {
		iself->fColumnOfCaret = in_pos;
		iself->fLineOfCaret = 0;
	}

	new_x = new_y = 0;
	l = 0;
	list = &(iself->fLines);
	if (TextBox_LineListBeginVisit(list, slim_pix_nil, &visit)) {
		linep =TextBox_LineListVisitFirst(list, &visit);
		while (linep != slim_nil) {
			if ((linep->fStartPos <= in_pos) && (in_pos <= (linep->fStartPos + linep->fLineLen))) {
				new_x = in_pos - linep->fStartPos;
				new_y = l;
				break;
			}
			linep = TextBox_LineListVisitNext(list, &visit);
			l ++;
		}
		TextBox_LineListEndVisit(list, &visit);
	} else {
		/* error ? */
	}
	if (iTTextBoxArea_SetCaretXY(iself, new_x, new_y)) {
		iTTextBox_UpdateAttribute(o);
	}
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaret(iTTextBox *o, slim_int in_dir)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int current_x, current_y, current_top, sstart, slen, dir;

	SLIM_ENTER(TTextBoxArea_MoveCaret);

	iTTextBox_SelectedRange(o, &sstart, &slen, &dir);

	if (slen > 0 && in_dir != 0) {
		slim_int start, end;

		switch (dir) {
		case SLIM_TEXTBOX_DIRECTION_LEFT:
			start = sstart - slen;
			end = sstart;
			break;
		case SLIM_TEXTBOX_DIRECTION_RIGHT:
		default:
			start = sstart;
			end = sstart + slen;
			break;
		}
		switch (in_dir) {
		case SLIM_VK_LEFT:
		case SLIM_VK_UP:
			iTTextBox_SetSelectedRange(o, start, 0, dir);
			iTTextBox_UpdateAttribute(o);
			return slim_true;
		case SLIM_VK_PAGE_UP:
			iTTextBox_SetSelectedRange(o, start, 0, dir);
			break;
		case SLIM_VK_RIGHT:
		case SLIM_VK_DOWN:
			iTTextBox_SetSelectedRange(o, end, 0, dir);
			iTTextBox_UpdateAttribute(o);
			return slim_true;
		case SLIM_VK_PAGE_DOWN:
			iTTextBox_SetSelectedRange(o, end, 0, dir);
			break;
		default:
			break;
		}
	}

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;
	current_top = iself->fLineOfTop;

	switch (in_dir) {
	case SLIM_VK_LEFT:
		iTTextBoxArea_MoveCaretLeft(iself, slim_true);
		break;
	case SLIM_VK_RIGHT:
		iTTextBoxArea_MoveCaretRight(iself, slim_true);
		break;
	case SLIM_VK_UP:
		iTTextBoxArea_MoveCaretUp(iself, slim_true);
		break;
	case SLIM_VK_DOWN:
		iTTextBoxArea_MoveCaretDown(iself, slim_true);
		break;
	case SLIM_VK_PAGE_UP:
		iTTextBoxArea_MoveCaretPageUp(iself, slim_true);
		break;
	case SLIM_VK_PAGE_DOWN:
		iTTextBoxArea_MoveCaretPageDown(iself, slim_true);
		break;
	case 0: /* SPECIAL: Invalidate Caret rect */
		{
			TRect crect;
			iTTextBoxArea_CaretRect(iself, &crect);
			iTTextBox_CbInvalRect(iself, &crect);
			break;
		}
	}
	if ((current_x == iself->fColumnOfCaret) && (current_y == iself->fLineOfCaret) && (current_top == iself->fLineOfTop)) {
		return slim_false;
	}
	iTTextBox_UpdateAttribute(o);
	return slim_true;
}

SLIM_PRIVATE slim_int
iTTextBoxArea_SeekCaretPos(iTTextBox *o, slim_int in_dir)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	TTextBoxLine line;
	slim_int current_x, current_y, sstart, slen, dir, pos;

	SLIM_ENTER(TTextBoxArea_MoveCaret);

	iTTextBox_SelectedRange(o, &sstart, &slen, &dir);

	if (slen > 0 && in_dir != 0) {
		slim_int start, end;

		switch (dir) {
		case SLIM_TEXTBOX_DIRECTION_LEFT:
			start = sstart - slen;
			end = sstart;
			break;
		case SLIM_TEXTBOX_DIRECTION_RIGHT:
		default:
			start = sstart;
			end = sstart + slen;
			break;
		}
		switch (in_dir) {
		case SLIM_VK_LEFT:
		case SLIM_VK_UP:
			return start;
		case SLIM_VK_RIGHT:
		case SLIM_VK_DOWN:
			return end;
		case SLIM_VK_PAGE_UP:
		case SLIM_VK_PAGE_DOWN:
		default:
			break;
		}
	}

	/* preserve old value */
	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;

	switch (in_dir) {
	case SLIM_VK_LEFT:
		iTTextBoxArea_MoveCaretLeft(iself, slim_false);
		break;
	case SLIM_VK_RIGHT:
		iTTextBoxArea_MoveCaretRight(iself, slim_false);
		break;
	case SLIM_VK_UP:
		iTTextBoxArea_MoveCaretUp(iself, slim_false);
		break;
	case SLIM_VK_DOWN:
		iTTextBoxArea_MoveCaretDown(iself, slim_false);
		break;
	case SLIM_VK_PAGE_UP:
		iTTextBoxArea_MoveCaretPageUp(iself, slim_false);
		break;
	case SLIM_VK_PAGE_DOWN:
		iTTextBoxArea_MoveCaretPageDown(iself, slim_false);
		break;
	default:
		break;
	}

	pos = iself->fColumnOfCaret;
	if ((iTTextBoxArea_NumOfLine(iself) != 0) && (iself->fLineOfCaret != 0)) {
		iTTextBoxArea_GetNthTTextBoxLine(iself, iself->fLineOfCaret, &line);
		pos += line.fStartPos;
	}

	/* cancel previous change */
	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	return pos;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_DoScroll(iTTextBox *o, slim_int in_dx, slim_int in_dy)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int old_y;
#endif
	slim_int new_x, new_y;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	old_y = new_y = iself->fLineOfTop;
#else
	new_y = iself->fLineOfTop;
#endif

	SLIM_ENTER(TTextBoxArea_DoScroll);

	if (!iTTextBox_IsShowing(iself)) {
		return slim_false;
	}
	if (in_dx != 0) {
		/* XXX Not Implemented */
	}
	if (in_dy != 0) {
		/* Virtical Scroll */
		if (in_dy < 0) {
			/* up */
			new_y += in_dy;
			if (new_y < 0) {
				new_y = 0;
			}
		} else if (in_dy > 0) {
			/* down */
			slim_int lines = iTTextBoxArea_NumOfLine(iself) - iTTextBoxArea_MaxLines(iself);
			new_y += in_dy;
			if (new_y > lines) {
				new_y = lines;
			}
		}
	}
	new_x = 0;
	iTTextBox_SetScrollPos(iself, new_x, new_y);
	return slim_true; /* XXX */
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_SetScrollPos(iTTextBox *o, slim_int in_x, slim_int in_y)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int lines;

	SLIM_ENTER(TTextBoxArea_SetScrollPos);

	if (!iTTextBox_IsShowing(iself)) {
		return slim_true;
	}

	/* XXX X axis not implemented */

	if (in_y < 0) {
		in_y = 0;
	}
	lines = iTTextBoxArea_NumOfLine(iself) - iTTextBoxArea_MaxLines(iself);
	if (lines < 0) {
		iself->fLineOfTop = 0;
		return slim_true;
	}
	if (in_y > lines) {
		in_y = lines;
	}

	if (in_y != iself->fLineOfTop) {
		iself->fLineOfTop = in_y;
		iTTextBox_InvalAll(iself);
		iTTextBoxArea_SetVScrollbar(iself);
	}

	return slim_true;
}

SLIM_PRIVATE slim_int
iTTextBoxArea_PageSize(iTTextBox *iself)
{
	slim_int a, b;

	a = iself->fHeight + ((iTTextBoxArea *)iself)->fLineSkip;
	b = iself->fFontMetrics.fHeight + ((iTTextBoxArea *)iself)->fLineSkip;
	return (b == 0) ? 1 : (a / b);	/* Ugh! */
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_EvPaint(iTTextBox *o, struct TEvent_ *in_event, slim_opaque in_g)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	TTextBoxLineList *list;
	TTextBoxLineListVisit visit;
	TTextBoxLine *linep;
	TRect vrect,lrect;
	slim_pix pix;
	slim_bool inval_all = slim_false;
	slim_int l;
	TAttributedStringSegment seg;

	SLIM_ENTER(iTTextBoxArea_EvPaint);

	if (!iTTextBox_IsShowing(iself)) {
		return slim_false;
	}

	iTTextBox_CbVisibleRect(iself, in_g, &vrect);
	/* SLIM_DP(("VisibleRect %d,%d,%d,%d", vrect.fX, vrect.fY, vrect.fWidth, vrect.fHeight)); */
	if (TRect_IsEmpty(&vrect)) {
		return slim_true;
	}
	iTTextBox_CbFillBG(iself, in_g, slim_nil, slim_false);
	if ((vrect.fX == 0) && (vrect.fY == 0) && (vrect.fWidth == SUPER(iself)->fWidth) && (vrect.fHeight == SUPER(iself)->fHeight)) {
		inval_all = slim_true;
	}

	TRect_SetXYWH(&lrect, 0, 0, SUPER(iself)->fWidth, SUPER(iself)->fFontMetrics.fHeight + iself->fLineSkip);
	list = &(iself->fLines);
	if (TextBox_LineListBeginVisit(list, slim_pix_nil, &visit)) {
		pix = TextBox_LineListNth(list, iself->fLineOfTop);
		linep =TextBox_LineListVisitAt(list, pix, &visit);
		l = iself->fLineOfTop;
		TAttributedString_SegmentBeginVisit(&(SUPER(iself)->fAString), &seg);
		while (linep != slim_nil) {
			slim_int x, len;

			if (!TRect_IntersectRect(&lrect, &vrect, slim_nil)) {
				goto next;
			}

			if (!inval_all || (l == iself->fLineOfCaret)) {
				iTTextBox_CbFillBG(iself, in_g, &lrect, (l == iself->fLineOfCaret));
			}

			TAttributedString_SegmentVisitOffset(&seg, linep->fStartPos);
			x = 0;
			len = linep->fLineLen;
			while (seg.fLength != 0) {
				if (len > seg.fLength) {
					x += iTTextBox_DrawSS(SUPER(iself), in_g, x, lrect.fY, &(seg.fBuf[seg.fOffset]), seg.fLength, seg.fOffset, seg.fAttr);
					if (x > SUPER(iself)->fWidth) {
						break;
					}
					len -= seg.fLength;
				} else {
					iTTextBox_DrawSS(SUPER(iself), in_g, x, lrect.fY, &(seg.fBuf[seg.fOffset]), len, seg.fOffset, seg.fAttr);
					break;
				}
				TAttributedString_SegmentVisitNext(&seg);
			}
			if (l == iself->fLineOfCaret) {
				iTTextBox_DrawCaret(iself, in_g, linep->fStartPos, linep->fStartPos + iself->fColumnOfCaret, lrect.fY);
			}

next:
			TRect_Offset(&lrect, 0, SUPER(iself)->fFontMetrics.fHeight + iself->fLineSkip);
			if (lrect.fY >= SUPER(iself)->fHeight) {
				break;
			}
			linep = TextBox_LineListVisitNext(list, &visit);
			l ++;
		}
		TAttributedString_SegmentEndVisit(&(SUPER(iself)->fAString), &seg);
		TextBox_LineListEndVisit(list, &visit);
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_EvKeyDown(iTTextBox *o, struct TEvent_ *in_event)
{
	iTTextBoxArea *iself = (iTTextBoxArea*)o;
	slim_int key = in_event->fKeyChar;
	slim_int old_line = iself->fLineOfCaret;
	slim_int old_top = iself->fLineOfTop;
	slim_int old_linenum = iTTextBoxArea_NumOfLine(iself);
	slim_int pos = iTTextBox_CaretPos(iself);
	TRect crect;

	SLIM_ENTER(TTextBoxArea_EvKeyDown);

	switch (in_event->fKeyCode) {
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
	case SLIM_VK_PAGE_UP:
	case SLIM_VK_PAGE_DOWN:
		iTTextBoxArea_CaretRect(iself, &crect);
		if (iTTextBox_MoveCaret(iself, in_event->fKeyCode)) {
			if (iself->fLineOfTop != old_top) {
				iTTextBoxArea_SetVScrollbar(iself);
				iTTextBox_InvalAll(iself);
			} else {
				iTTextBox_CbInvalRect(iself, &crect);
				iTTextBoxArea_CaretRect(iself, &crect);
				iTTextBox_CbInvalRect(iself, &crect);
			}
		}
		return slim_true;
	case SLIM_VK_ENTER:
		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		}
		if (iTTextBox_IsIgnoreEnter(iself)) {
			return slim_false;
		}
		if (iTTextBoxArea_LimitLines(iself) > 0) {
			if (iTTextBoxArea_LimitLines(iself) >= iTTextBoxArea_NumOfLine(iself)) {
				iTTextBox_CbNotify(iself, SLIM_TEXTBOX_ST_ERR_LIMIT_LINE, 0);
				return slim_true;
			}
		}

		if (iTTextBox_InsertSS(iself, pos, SLIM_T("\012"), 1)) {
			iTTextBox_InvalAll(iself);
			iTTextBoxArea_SetVScrollbar(iself);
		}
		return slim_true;
	case SLIM_VK_DELETE: /* DEL */
		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		} else {
			slim_pix l;
			TTextBoxLine line;

			if (iTTextBox_EvKeyDown_DEL(iself)) {
				l = TextBox_LineListNth(&(iself->fLines), old_line);
				if (l == slim_pix_nil) {
					line.fStartPos = -1;
				} else {
					TextBox_LineListGetItem(&(iself->fLines), l, &line);
				}
				if (iTTextBoxArea_NumOfLine(iself) != old_linenum) {
					iTTextBox_InvalAll(iself);
					iTTextBoxArea_SetVScrollbar(iself);
				}
				iTTextBoxArea_InvalLine(iself, old_line, slim_true);
			}
		}
		return slim_true;
	case SLIM_VK_BACK_SPACE: /* BS */
		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		} else {
			slim_pix l;
			slim_int old_startpos;
			TTextBoxLine line;

			l = TextBox_LineListNth(&(iself->fLines), old_line);
			TextBox_LineListGetItem(&(iself->fLines), l, &line);
			old_startpos = line.fStartPos;
			if (iTTextBox_EvKeyDown_BS(iself)) {
				l = TextBox_LineListNth(&(iself->fLines), old_line);
				if (l == slim_pix_nil) {
					line.fStartPos = -1;
				} else {
					TextBox_LineListGetItem(&(iself->fLines), l, &line);
				}
				if (iTTextBoxArea_NumOfLine(iself) != old_linenum) {
					iTTextBox_InvalAll(iself);
					iTTextBoxArea_SetVScrollbar(iself);
				}
				if (iself->fLineOfCaret != old_line) {
					iTTextBox_InvalAll(iself);
					iTTextBoxArea_SetVScrollbar(iself);
				} else if (line.fStartPos != old_startpos) {
					iTTextBoxArea_InvalLine(iself, old_line - 1, slim_true);
				} else {
					iTTextBoxArea_InvalLine(iself, old_line, slim_true);
				}
			}
		}
		return slim_true;
	}

	if (key != SLIM_CHAR_UNDEFINED) {
		slim_char tmp;

		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		}
		tmp = (slim_char)key;
		if (iTTextBox_InsertSS(iself, pos, &tmp, 1)) {
			if (iTTextBoxArea_NumOfLine(iself) != old_linenum) {
				iTTextBox_InvalAll(iself);
				iTTextBoxArea_SetVScrollbar(iself);
			} else {
				iTTextBoxArea_InvalLine(iself, old_line, slim_true);
			}
		}
		return slim_true;
	}
	return slim_false;
}

/* Utility functions */

SLIM_PRIVATE slim_bool
iTTextBoxArea_GetNthTTextBoxLine(iTTextBoxArea *iself, slim_int line, TTextBoxLine *out_line)
{
	slim_pix p;
	SLIM_ENTER(TTextBoxArea_GetNthTTextBoxLine);

	p = TextBox_LineListNth(&(iself->fLines), line);
	if (p == slim_pix_nil) {
		return slim_false;
	}
	TextBox_LineListGetItem(&(iself->fLines),p , out_line);
	return slim_true;
}

slim_int
iTTextBoxArea_NumOfLine(iTTextBoxArea *iself)
{
	SLIM_ENTER(TTextBoxArea_NumOfLine);
	return TextBox_LineListLength(&(iself->fLines));
}

SLIM_PRIVATE slim_int
iTTextBoxArea_MaxLines(iTTextBoxArea *iself)
{
	slim_int a, b;
	SLIM_ENTER(TTextBoxArea_MaxLines);

	a = (SUPER(iself)->fHeight + iself->fLineSkip);
	b = (SUPER(iself)->fFontMetrics.fHeight + iself->fLineSkip);
	
	return (b == 0) ? 1 : (a / b);	/* Ugh! */
}

SLIM_PRIVATE void
iTTextBoxArea_RecalcTopOfLine(iTTextBoxArea *iself)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int line, column, lineheight;
#else
	slim_int line, lineheight;
#endif
	line = iself->fLineOfCaret;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	column = iself->fColumnOfCaret;
#endif
	lineheight = SUPER(iself)->fFontMetrics.fHeight + iself->fLineSkip;
	
	SLIM_ENTER(TTextBoxArea_RecalcTopOfLine);

	/* Recalc Top */ 
	if (SUPER(iself)->fHeight <= lineheight - iself->fLineSkip) {
		iself->fLineOfTop = line;
		return;
	}

	if (line <= iself->fLineOfTop) {
		iself->fLineOfTop = line;
		return;
	} else if (line >= iself->fLineOfTop + iTTextBoxArea_PageSize(SUPER(iself))) {
		iself->fLineOfTop = line - iTTextBoxArea_PageSize(SUPER(iself)) + 1;
	}
	/* Otherwise nothing to do */
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_SetCaretXY(iTTextBoxArea *iself, slim_int in_x, slim_int in_y)
{
	slim_int old_top = iself->fLineOfTop;
	/* XXX need args range check */
	SLIM_ENTER(TTextBoxArea_SetCaretXY);
	
	if ((in_x == iself->fColumnOfCaret) && (in_y == iself->fLineOfCaret)) {
		return slim_false;
	}
	iself->fLineOfCaret = in_y;
	iself->fColumnOfCaret = in_x;
	
	iTTextBoxArea_RecalcTopOfLine(iself);
	iTTextBoxArea_RecalcXpixOfCaret(iself);
	iTTextBox_InvalAll(iself);
	if (iself->fLineOfTop != old_top) {
		iTTextBoxArea_SetVScrollbar(iself);
	}
	return slim_true;
}

SLIM_PRIVATE slim_int
iTTextBoxArea_RecalcOneLine(iTTextBoxArea *iself, slim_int in_head, slim_int in_remain, TTextBoxLine *out_linep)
{
	slim_int old_i, new_i, line_len, skip;
	slim_char *string;
	slim_int width;
	slim_int *array, array_size;

	/* SLIM_DP(("head = %d, remain = %d", in_head, in_remain)); */
	width = SUPER(iself)->fWidth;

	out_linep->fFlag = 0;
	old_i = 0;
	skip = 0;

	string = TAttributedString_Lock(&(SUPER(iself)->fAString));
	new_i = iTTextBox_NextLFPos(iself, &string[in_head] , in_remain, old_i);
	array = iTTextBox_NewWidthEachChars(iself, &string[in_head], new_i, &array_size);
	if (array == slim_nil) {
		TAttributedString_Unlock(&(SUPER(iself)->fAString));
		return 0;
	}

	/* get next LF position */
	SLIM_ASSERT(new_i != -1);
	SLIM_ASSERT(new_i <= in_remain);

	if (new_i > array_size || width < array[new_i]) {
		old_i = iTTextBox_NextCaretPos(iself, &string[in_head], in_remain, 0);
		while (slim_true) {
			/* termination */
			if (old_i >= in_remain) {
				line_len = in_remain; /* normaly old_i == remain */
				skip = in_remain;
				break;
			}

			/* get next character position */
			new_i = iTTextBox_NextCaretPos(iself, &string[in_head], in_remain, old_i);
			SLIM_ASSERT(new_i != old_i);
			SLIM_ASSERT(new_i != -1);
			SLIM_ASSERT(new_i <= in_remain);

			if (new_i > array_size || width < array[new_i]) {
				out_linep->fFlag |= LINEFLAG_CONTINUE;
				line_len = old_i;
				skip = old_i;
				break;
			}
			old_i = new_i;
		}
	} else if (string[in_head + new_i] == SLIM_C('\012')) {
		/* line-feed */
		line_len = new_i;
		skip = new_i + 1;
		out_linep->fFlag |= LINEFLAG_HAVELF;
	} else {
		line_len = new_i;
		skip = new_i;
	}
	TAttributedString_Unlock(&(SUPER(iself)->fAString));
	iTTextBox_DeleteWidthEachChars(iself, array);

	/* XXX */
	SLIM_ASSERT(skip != 0);

	out_linep->fStartPos = in_head;
	out_linep->fLineLen = line_len;

	/* SLIM_DP(("Start = %d, LineLen = %d", in_head, line_len)); */
	return skip;
}

SLIM_PRIVATE void
iTTextBoxArea_RecalcLines(iTTextBoxArea *iself, slim_int in_hint_pos, slim_int in_hint_len)
{
	slim_char *string;
	slim_int head, remain, len;
	TTextBoxLine line;
	SLIM_ENTER(TTextBoxArea_RecalcLines);

#if 0 /* This may not work for last line... */
	if (!(in_hint_pos == 0 && in_hint_len == 0)) {
		/* Partial recalc */
		TTextBoxLineList *list;
		TTextBoxLine *linep;
		slim_pix p, q, prev;
		slim_int flag;

		list = &(iself->fLines);
		prev = slim_pix_nil;
		p = TextBox_LineListFirst(list);
		while (p) {
			linep = TextBox_LineListLockItem(list, p);
			/* SLIM_DP(("line: Start=%d, Len=%d",linep->fStartPos, linep->fLineLen)); */
			/* XXX may be binary search */
			if ((linep->fStartPos <= in_hint_pos) && ((linep->fStartPos + linep->fLineLen) >= in_hint_pos)) {
				head = linep->fStartPos;
				remain = in_hint_len + ((linep->fFlag & LINEFLAG_HAVELF) ? 1 : 0);
				flag = LINEFLAG_CONTINUE; /* always remove 1 line */
				do {
					if ((!(flag & LINEFLAG_CONTINUE)) && (in_hint_len < 0) && linep->fStartPos > (in_hint_pos + (-in_hint_len))) {
						TextBox_LineListUnlockItem(list, p);
						break;
					}
					remain += linep->fLineLen;
					flag = linep->fFlag;
					TextBox_LineListUnlockItem(list, p);
					q = p;
					p = TextBox_LineListNext(list, p);
					TextBox_LineListRemove(list, q);
				} while(p && ((flag & LINEFLAG_CONTINUE)||(in_hint_len < 0)) && ((linep = TextBox_LineListLockItem(list, p))) != 0);

				p = prev;
				while (remain > 0) {
					slim_int skip = iTTextBoxArea_RecalcOneLine(iself, head, remain, &line);
					p = TextBox_LineListInsertAfter(&(iself->fLines), p, &line);
					head += skip;
					remain -= skip;
				}

				if (p == slim_pix_nil) {
					/* contents became empty, supply empty line info */
					line.fStartPos = TAttributedString_Length(&(SUPER(iself)->fAString));
					line.fLineLen = 0;
					line.fFlag = 0;
					TextBox_LineListAppend(&(iself->fLines), &line);
				} else {
					p = TextBox_LineListNext(list, p);
					while (p) {
						linep = TextBox_LineListLockItem(list, p);
						linep->fStartPos += in_hint_len;
						TextBox_LineListUnlockItem(list, p);
						p = TextBox_LineListNext(list, p);
					}
				}
				return;	/* OK and return */
			}
			TextBox_LineListUnlockItem(list, p);
			prev = p;
			p = TextBox_LineListNext(list, p);
		}
		SLIM_ASSERT(p != slim_pix_nil);
		/* Ugh! Though for fail safe ! */
	}
#endif
	/* otherwise recalc all */

	TextBox_LineListMakeEmpty(&(iself->fLines)); 
	remain = TAttributedString_Length(&(SUPER(iself)->fAString));
	head = 0;

	while (remain > 0) {
		slim_int skip = iTTextBoxArea_RecalcOneLine(iself, head, remain, &line);
		TextBox_LineListAppend(&(iself->fLines), &line);

		head += skip;
		remain -= skip;
	}

	string = TAttributedString_Lock(&(SUPER(iself)->fAString));
	len = TAttributedString_Length(&(SUPER(iself)->fAString));
	if ((len == 0) || (string[len - 1] == SLIM_C('\012'))) {
		line.fStartPos = TAttributedString_Length(&(SUPER(iself)->fAString));
		line.fLineLen = 0;
		line.fFlag = 0;
		TextBox_LineListAppend(&(iself->fLines), &line);
	}
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	SUPER(iself)->fFlag &= ~SLIM_TEXTAREA_FLAG_NEEDRECALCLINES;
	return;
}

SLIM_PRIVATE void
iTTextBoxArea_SetVScrollbar(iTTextBoxArea *iself)
{
	SLIM_ENTER(TTextBoxArea_SetVScrollbar);

	if (!iTTextBox_IsShowing(iself)) {
		return;
	}
	iTTextBox_CbSetVScrollbar(iself, iTTextBoxArea_NumOfLine(iself), iself->fLineOfTop, iTTextBoxArea_MaxLines(iself));
}

SLIM_PRIVATE slim_int
iTTextBoxArea_LineFlag(iTTextBoxArea *iself, slim_int line)
{
	slim_int result;
	slim_pix p;
	TTextBoxLine *iline;

	SLIM_ENTER(TTextBoxArea_LineFlag);

	p = TextBox_LineListNth(&(iself->fLines), line);
	iline = TextBox_LineListLocateItem(&(iself->fLines),p);

	result = iline->fFlag;

	TextBox_LineListUnlocateItem(&(iself->fLines), p);
	return result;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_RecalcXpixOfCaret(iTTextBoxArea *iself)
{
	TTextBoxLine line;
	slim_char *s;

	iTTextBoxArea_GetNthTTextBoxLine(iself, iself->fLineOfCaret, &line);
	s = TAttributedString_Lock(&(SUPER(iself)->fAString)) + line.fStartPos;
	iself->fPrevXpixOfCaret = iTTextBox_WidthSS(SUPER(iself), s, iself->fColumnOfCaret);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));
	return slim_true;
}


SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaretLeft(iTTextBoxArea *iself, slim_bool in_indeed)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int current_x, current_y, new_x, lines, flag, len;
#else
	slim_int current_x, current_y, new_x, len;
#endif
	slim_char *s;
	TTextBoxLine line;

	SLIM_ENTER(TTextBoxArea_MoveCaretLeft);

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	lines = iTTextBoxArea_NumOfLine(iself);
#else
	iTTextBoxArea_NumOfLine(iself);
#endif
	iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	flag = line.fFlag;
#endif
	len = line.fLineLen;
	s = TAttributedString_Locate(&(SUPER(iself)->fAString)) + line.fStartPos;
	new_x = iTTextBox_PrevCaretPos(iself, s, len, current_x);
	TAttributedString_Unlocate(&(SUPER(iself)->fAString));

	if (new_x == -1) {
		if (current_y > 0) {
			current_y --;
			iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
			current_x = line.fLineLen;
			if (line.fFlag & LINEFLAG_CONTINUE) {
				s = TAttributedString_Locate(&(SUPER(iself)->fAString)) + line.fStartPos;
				current_x = iTTextBox_PrevCaretPos(iself, s, current_x, current_x);
				TAttributedString_Unlocate(&(SUPER(iself)->fAString));
				SLIM_ASSERT(current_x != -1);
			}
		}
	} else {
		current_x = new_x;
	}

	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	if (in_indeed) {
		if (iself->fLineOfCaret < iself->fLineOfTop) {
			iTTextBox_DoScroll(iself, 0, -1);
		}
		iTTextBoxArea_RecalcXpixOfCaret(iself);
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaretRight(iTTextBoxArea *iself, slim_bool in_indeed)
{
	slim_int current_x, current_y, new_x, lines, flag, len;
	slim_char *s;
	TTextBoxLine line;

	SLIM_ENTER(TTextBoxArea_MoveCaretRight);

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;

	lines = iTTextBoxArea_NumOfLine(iself);
	flag = iTTextBoxArea_LineFlag(iself, current_y);
	iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
	len = line.fLineLen;
	s = TAttributedString_Locate(&(SUPER(iself)->fAString)) + line.fStartPos;
	new_x = iTTextBox_NextCaretPos(iself, s, len, current_x);
	TAttributedString_Unlocate(&(SUPER(iself)->fAString));

	if (((new_x == len) && (flag & LINEFLAG_CONTINUE)) || (new_x == -1)) {
		if (current_y < (lines - 1)) {
			if (new_x == -1 && (flag & LINEFLAG_CONTINUE)) {
				current_y ++;
				iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
				s += len;
				len = line.fLineLen;
				current_x = iTTextBox_NextCaretPos(iself, s, len, 0);
				if (current_x == -1) {
					current_x = 0;
				}
			} else {
				current_y ++;
				current_x = 0;
			}
		}
	} else {
		current_x = new_x;
	}

	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	if (in_indeed) {
		iTTextBoxArea_RecalcTopOfLine(iself);
		iTTextBoxArea_RecalcXpixOfCaret(iself);
	}

	return slim_true;
}

SLIM_PRIVATE slim_int
iTTextBoxArea_Xpix2CaretPos(iTTextBoxArea *iself, slim_char *in_s, slim_int in_len, slim_int in_x)
{
	slim_int old_pos, old_diff, new_pos, new_x, new_diff, result;
	slim_int *array, array_size;

	SLIM_ENTER(TTextBoxArea_Xpix2CaretPos);

	if (in_len == 0) {
		return 0;
	}

	old_pos = 0;
	old_diff = in_x;
	array = iTTextBox_NewWidthEachChars(iself, in_s, in_len, &array_size);
	if (array == slim_nil) {
		return 0;
	}

	while (slim_true) {
		new_pos = iTTextBox_NextCaretPos(iself, in_s, in_len, old_pos);
		if (new_pos == -1 || new_pos > array_size) {
			result = old_pos;
			break;
		}
		new_x = array[new_pos];
		new_diff = SLIM_ABS(new_x - in_x); 
		if (new_diff > old_diff) {
			result = old_pos;
			break;
		}
		old_pos = new_pos;
		old_diff = new_diff;
	}

	iTTextBox_DeleteWidthEachChars(iself, array);
	return result;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaretUp(iTTextBoxArea *iself, slim_bool in_indeed)
{
	slim_int current_x, current_y, len;
	slim_char *s;
	TTextBoxLine line;

	SLIM_ENTER(TTextBoxArea_MoveCaretUp);

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;

	if (current_y > 0) {
		current_y --;
	} else {
		return slim_false;
	}

	iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
	len = line.fLineLen;
	s = TAttributedString_Lock(&(SUPER(iself)->fAString)) + line.fStartPos;
	current_x = iTTextBoxArea_Xpix2CaretPos(iself, s, len, iself->fPrevXpixOfCaret);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	if (in_indeed) {
		if (iself->fLineOfCaret < iself->fLineOfTop) {
			iTTextBox_DoScroll(iself, 0, -1);
		}
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaretDown(iTTextBoxArea *iself, slim_bool in_indeed)
{
	slim_int current_x, current_y, lines, len;
	slim_char *s;
	TTextBoxLine line;

	SLIM_ENTER(TTextBoxArea_MoveCaretDown);

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;
	lines = iTTextBoxArea_NumOfLine(iself);

	if (current_y < (lines - 1)) {
		current_y ++;
	} else {
		return slim_false;
	}

	iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
	len = line.fLineLen;
	s = TAttributedString_Lock(&(SUPER(iself)->fAString)) + line.fStartPos;
	current_x = iTTextBoxArea_Xpix2CaretPos(iself, s, len, iself->fPrevXpixOfCaret);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	if (in_indeed) {
		iTTextBoxArea_RecalcTopOfLine(iself);
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaretPageUp(iTTextBoxArea *iself, slim_bool in_indeed)
{
	slim_int current_x, current_y, len;
	slim_char *s;
	TTextBoxLine line;

	SLIM_ENTER(TTextBoxArea_MoveCaretUp);

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;

	current_y -= iTTextBoxArea_MaxLines(iself);
	if (current_y < 0) {
		current_y = 0;
	}

	iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
	len = line.fLineLen;
	s = TAttributedString_Lock(&(SUPER(iself)->fAString)) + line.fStartPos;
	current_x = iTTextBoxArea_Xpix2CaretPos(iself, s, len, iself->fPrevXpixOfCaret);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	if (in_indeed) {
		if (iself->fLineOfCaret < iself->fLineOfTop) {
			iTTextBox_DoScroll(iself, 0, - iTTextBoxArea_MaxLines(iself));
		}
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxArea_MoveCaretPageDown(iTTextBoxArea *iself, slim_bool in_indeed)
{
	slim_int current_x, current_y, scrolled, lines, len;
	slim_char *s;
	TTextBoxLine line;

	SLIM_ENTER(TTextBoxArea_MoveCaretDown);

	current_x = iself->fColumnOfCaret;
	current_y = iself->fLineOfCaret;
	lines = iTTextBoxArea_NumOfLine(iself);

	current_y += iTTextBoxArea_MaxLines(iself);
	if (current_y >= lines) {
		current_y = lines - 1;
	}

	scrolled = current_y - iself->fLineOfCaret;
	iTTextBoxArea_GetNthTTextBoxLine(iself, current_y, &line);
	len = line.fLineLen;
	s = TAttributedString_Lock(&(SUPER(iself)->fAString)) + line.fStartPos;
	current_x = iTTextBoxArea_Xpix2CaretPos(iself, s, len, iself->fPrevXpixOfCaret);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	iself->fColumnOfCaret = current_x;
	iself->fLineOfCaret = current_y;

	if (in_indeed) {
		iTTextBox_DoScroll(iself, 0, scrolled);
		iTTextBoxArea_RecalcTopOfLine(iself);
	}

	return slim_true;
}

SLIM_PRIVATE void
iTTextBoxArea_InvalLine(iTTextBoxArea *iself, slim_int in_line, slim_bool in_cont)
{
	TTextBoxLineList *list;
	TTextBoxLineListVisit visit;
	TTextBoxLine *linep;
	slim_pix pix;
	TRect rect;
	slim_int dline = in_line - iself->fLineOfTop;
	slim_int lineheight = SUPER(iself)->fFontMetrics.fHeight + iself->fLineSkip;
	SLIM_ENTER(iTTextBoxArea_InvalLine);

	if (dline < 0 || dline > iTTextBoxArea_MaxLines(iself)) {
		return;
	}

	TRect_SetXYWH(&rect, 0, dline * lineheight, SUPER(iself)->fWidth, lineheight);
	if (!in_cont) {
		iTTextBox_CbInvalRect(iself, &rect);
		return;
	}

	list = &(iself->fLines);
	if (TextBox_LineListBeginVisit(list, slim_pix_nil, &visit)) {
		pix = TextBox_LineListNth(list, in_line);
		linep = TextBox_LineListVisitAt(list, pix, &visit);
		while (linep != slim_nil) {
			iTTextBox_CbInvalRect(iself, &rect);

			if (!(linep->fFlag & LINEFLAG_CONTINUE)) {
				break;
			}
			TRect_Offset(&rect, 0, lineheight);
			linep = TextBox_LineListVisitNext(list, &visit);
		}
		TextBox_LineListEndVisit(list, &visit);
	}

	return;
}

SLIM_PRIVATE void
iTTextBoxArea_CaretRect(iTTextBoxArea *iself, TRect *out_rect)
{
	TTextBoxLine line;
	TRect crect;
	slim_char *string;
	slim_int pos;
	slim_int sx,sy;

	SLIM_ENTER(TTextBoxArea_CaretRect);

	string = TAttributedString_Lock(&(SUPER(iself)->fAString));
	iTTextBoxArea_GetNthTTextBoxLine(iself, iself->fLineOfCaret, &line);
	pos = line.fStartPos;
	sx = iTTextBox_WidthSS(SUPER(iself), &string[pos], iself->fColumnOfCaret);
	sy = (iself->fLineOfCaret - iself->fLineOfTop) * (SUPER(iself)->fFontMetrics.fHeight +iself->fLineSkip);

	TRect_SetXYWH(&crect, sx, sy, 0, SUPER(iself)->fFontMetrics.fHeight);
	iTTextBox_CbCaretRect(iself, &crect, string + pos + iself->fColumnOfCaret, out_rect);

	TAttributedString_Unlock(&(SUPER(iself)->fAString));
}

/* APIs */
void
iTTextBoxArea_SetLineSkip(iTTextBoxArea *iself, slim_int in_height)
{
	SLIM_ENTER(iTTextBoxArea_SetLineSkipHeight);
	iself->fLineSkip = in_height;
}

void
TTextBoxArea_SetLimitLines(TTextBoxArea self, slim_int in_limit)
{
	iTTextBoxArea *iself;

	SLIM_ENTER(TTextBox_SetLimitLength);
	iself = TTextBoxArea_Locate(self);
	iTTextBoxArea_SetLimitLines(iself, in_limit);
	TTextBoxArea_Unlocate(self);
}

slim_int
TTextBoxArea_LimitLines(TTextBoxArea self)
{
	iTTextBoxArea *iself;
	slim_int lines;

	SLIM_ENTER(TTextBox_LimitLength);
	iself = TTextBoxArea_Locate(self);
	lines = iTTextBoxArea_LimitLines(iself);
	TTextBoxArea_Unlocate(self);
	return lines;
}

