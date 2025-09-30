/*
	slim_textbox_field.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwave.h>

/* Class Variable */

#define SUPER(iself)	(&((iself)->fSuper))

/* temp temp */

/* Class definision */

SLIM_PRIVATE slim_bool iTTextBoxField_Constructor(iTTextBox *iself);
SLIM_PRIVATE void iTTextBoxField_SetSS(iTTextBox *iself, slim_char *in_s, slim_int in_len);
SLIM_PRIVATE slim_bool iTTextBoxField_InsertSS(iTTextBox *iself, slim_int in_pos, slim_char *in_str, slim_int in_len);
SLIM_PRIVATE slim_bool iTTextBoxField_InsertAS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as);
SLIM_PRIVATE void iTTextBoxField_DeleteChars(iTTextBox *iself, slim_int in_pos, slim_int in_len);
SLIM_PRIVATE void iTTextBoxField_Resize(iTTextBox *iself, slim_int in_width, slim_int in_height);
SLIM_PRIVATE void iTTextBoxField_Show(iTTextBox *iself);
SLIM_PRIVATE slim_int iTTextBoxField_CaretPos(iTTextBox *iself);
SLIM_PRIVATE slim_int iTTextBoxField_XY2Pos(iTTextBox *iself, slim_int in_x, slim_int in_y);
SLIM_PRIVATE void iTTextBoxField_SetCaretPos(iTTextBox *iself, slim_int in_pos);
SLIM_PRIVATE slim_bool iTTextBoxField_MoveCaret(iTTextBox *iself, slim_int in_dir);
SLIM_PRIVATE slim_int iTTextBoxField_SeekCaretPos(iTTextBox *o, slim_int in_dir);
SLIM_PRIVATE slim_bool iTTextBoxField_DoScroll(iTTextBox *iself, slim_int in_dx, slim_int in_dy);
SLIM_PRIVATE slim_bool iTTextBoxField_SetScrollPos(iTTextBox *iself, slim_int in_x, slim_int in_y);
SLIM_PRIVATE slim_int iTTextBoxField_PageSize(iTTextBox *iself);
SLIM_PRIVATE slim_bool iTTextBoxField_EvPaint(iTTextBox *iself, struct TEvent_ *in_event, slim_opaque in_g);
SLIM_PRIVATE slim_bool iTTextBoxField_EvKeyDown(iTTextBox *iself, struct TEvent_ *in_event);

struct iTTextBoxField_ {
	iTTextBox fSuper;

	slim_int fMinHStep;

	slim_int fColumnOfCaret;
	slim_int fColumnOfTop;
};


SLIM_ROM TTextBoxClass cSlim_TextBox_Class_Field = {
#ifdef SLIM_CONFIG_DEBUG
	SLIM_T("BASE_FIELD"),
#endif
	SLIM_TEXTBOX_TYPE_FIELD,
	sizeof(iTTextBoxField),
	{
		iTTextBoxField_Constructor,	/* Constructor */
		slim_nil,	/* Destructor */

		iTTextBoxField_SetSS,		/* fSetSS */
		iTTextBoxField_InsertSS,	/* fInsertSS */
		iTTextBoxField_InsertAS,	/* fInsertAS */
		iTTextBoxField_DeleteChars,	/* fDeleteChars */

		iTTextBoxSuper_SetWH,		/* fSetWH */
		iTTextBoxField_Resize,		/* fResize */

		iTTextBoxField_Show,		/* fShow */
		iTTextBoxSuper_Hide,		/* fHide */

		iTTextBoxField_CaretPos,	/* fCaretPos */
		iTTextBoxField_XY2Pos,		/* fXY2Pos */
		iTTextBoxField_SetCaretPos,	/* fSetCaretPos */
		iTTextBoxField_MoveCaret,	/* fMoveCaret */
		iTTextBoxField_SeekCaretPos,/* fSeekCaretPos */

		iTTextBoxField_DoScroll,	/* fDoScroll */
		iTTextBoxField_SetScrollPos,/* fSetScrollPos */
		iTTextBoxField_PageSize,	/* fPageSize */

		iTTextBoxSuper_NextCaretPos,/* fNextCaretPos */ 
		iTTextBoxSuper_NextLFPos,	/* fNextLFPos */ 

		iTTextBoxField_EvPaint,		/* fEvPaint */
		iTTextBoxField_EvKeyDown	/* fEvKeyDown */
	}
};

/* utility functions */

slim_bool iTTextBoxField_StepScroll(iTTextBoxField *iself, slim_int in_dir);

/* Method implementation */

SLIM_PRIVATE slim_bool
iTTextBoxField_Constructor(iTTextBox *o)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	SLIM_ENTER(iTTextArea_Constructor);

	iself->fMinHStep = 3;
	iself->fColumnOfCaret = 0;
	iself->fColumnOfTop = 0;
	return slim_true;
}

SLIM_PRIVATE void
iTTextBoxField_SetSS(iTTextBox *iself, slim_char *in_s, slim_int in_len)
{
	slim_int len;
	SLIM_ENTER(iTTextBoxField_SetSS);

	len = iTTextBox_NextLFPos(iself, in_s, in_len, 0);
	iTTextBoxSuper_SetSS(iself, in_s, len);
}

SLIM_PRIVATE slim_bool
iTTextBoxField_InsertSS(iTTextBox *iself, slim_int in_pos, slim_char *in_str, slim_int in_len)
{
	slim_int len, ret;
	SLIM_ENTER(TTextBoxField_InsertSS);

	len = iTTextBox_NextLFPos(iself, in_str, in_len, 0);
	ret = iTTextBoxSuper_InsertSS(iself, in_pos, in_str, len);
	if (ret > 0) {
		iTTextBox_SetCaretPos(iself, in_pos + ret);
		iTTextBox_SetSelectedRange(iself, in_pos + ret, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		return slim_true;
	}
	return slim_false;
}

SLIM_PRIVATE slim_bool
iTTextBoxField_InsertAS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as)
{
	slim_char *s;
	slim_int len, ret;

	SLIM_ENTER(TTextBoxField_InsertAS);

	s = TAttributedString_Lock(&(iself->fAString));
	len = iTTextBox_NextLFPos(iself, s, slim_strlen(s), 0);
	TAttributedString_Unlock(&(iself->fAString));

	ret = iTTextBoxSuper_InsertASS(iself, in_pos, in_as, len);
	if (ret > 0) {
		iTTextBox_SetCaretPos(iself, in_pos + ret);
		return slim_true;
	}
	return slim_false;
}

SLIM_PRIVATE void
iTTextBoxField_DeleteChars(iTTextBox *iself, slim_int in_pos, slim_int in_len)
{
	SLIM_ENTER(TTextBoxField_DeleteChars);

	iTTextBoxSuper_DeleteChars(iself, in_pos, in_len);
}

SLIM_PRIVATE void
iTTextBoxField_Resize(iTTextBox *iself, slim_int in_width, slim_int in_height)
{
	SLIM_ENTER(TTextBoxField_Resize);

	iTTextBoxSuper_Resize(iself, in_width, in_height);
}

SLIM_PRIVATE void
iTTextBoxField_Show(iTTextBox *iself)
{
	SLIM_ENTER(TTextBoxField_Show);

	iTTextBoxSuper_Show(iself);
}

SLIM_PRIVATE slim_int
iTTextBoxField_CaretPos(iTTextBox *o)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	SLIM_ENTER(TTextBoxField_CaretPos);

	return iself->fColumnOfCaret;
}

SLIM_PRIVATE slim_int
iTTextBoxField_XY2Pos(iTTextBox *o, slim_int in_x, slim_int in_y)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	slim_char *string;
	slim_int length;
	slim_int column_pos;
	slim_int head,old_i,new_i,i;
	slim_int *array, array_size;

	SLIM_ENTER(TTextBoxField_XY2Pos);

	string = TAttributedString_Lock(&(SUPER(iself)->fAString));
	length = TAttributedString_Length(&(SUPER(iself)->fAString));
	head = iself->fColumnOfTop;

	string += head;
	length -= head;
	array = iTTextBox_NewWidthEachChars(iself, string, length, &array_size);
	if (array == slim_nil) {
		TAttributedString_Unlock(&(SUPER(iself)->fAString));
		return -1;
	}

	i = 0; column_pos = 0;
	while (i < length) {
		old_i = i;
		new_i = iTTextBox_NextCaretPos(iself, string , length, i);
		if (new_i > array_size || in_x < array[new_i]) {
			column_pos = old_i;
			break;
		}
		i = new_i;
	}
	if (i >= length) {
		column_pos = length;
	}

	iTTextBox_DeleteWidthEachChars(iself, array);
	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	SLIM_DP(("return pos = %d", head + column_pos));
	return head + column_pos;
}

SLIM_PRIVATE void
iTTextBoxField_SetCaretPos(iTTextBox *o, slim_int in_pos)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	slim_char *str;
	slim_int length;
	slim_int new_pos;

	SLIM_ENTER(TTextBoxField_SetCaretPos);

	length = TAttributedString_Length(&(SUPER(iself)->fAString));
	if (in_pos < 0) {
		new_pos = 0;
	} else if (in_pos <= length) {
		new_pos = in_pos;
	} else {
		new_pos = length;
	}
	if (new_pos == iself->fColumnOfCaret) {
		return;
	}

	iself->fColumnOfCaret = new_pos;

	str = TAttributedString_Lock(&(SUPER(iself)->fAString));

	if (iself->fColumnOfCaret <= iself->fColumnOfTop) {
		iself->fColumnOfTop = iself->fColumnOfCaret - iself->fMinHStep;
		if (iself->fColumnOfTop < 0) {
			iself->fColumnOfTop = 0;
		}
		if (!iTTextBox_IsFirstByte(iself, str, length, iself->fColumnOfTop)) {
			iself->fColumnOfTop = iTTextBox_PrevCaretPos(iself, str, length, iself->fColumnOfTop);
		}
		if (iself->fColumnOfTop < 0) {
			iself->fColumnOfTop = 0;
		}
	} else {
		slim_char *s;
		slim_int len;
		slim_int w;

		s = str + iself->fColumnOfTop;
		len = iself->fColumnOfCaret - iself->fColumnOfTop;
		w = iTTextBox_WidthSS(SUPER(iself), s, len);
		if (w >= SUPER(iself)->fWidth) {
			slim_int *array, array_size;
			slim_int i;
			array = iTTextBox_NewWidthEachChars(iself, s, len, &array_size);
			if (array) {
				for (i = 0; i < len && i <= array_size; i++) {
					if ((w - array[i]) < SUPER(iself)->fWidth) {
						break;
					}
				}
				iTTextBox_DeleteWidthEachChars(iself, array);
			} else {
				i = array_size;
			}
			iself->fColumnOfTop += (i + iself->fMinHStep);

			if (!iTTextBox_IsFirstByte(iself, str, length, iself->fColumnOfTop)) {
				iself->fColumnOfTop = iTTextBox_NextCaretPos(iself, str, length, iself->fColumnOfTop);
			}
			if (iself->fColumnOfTop > length) {
				iself->fColumnOfTop = length;
			}
		}
	}
	TAttributedString_Unlock(&(SUPER(iself)->fAString));
	iTTextBox_UpdateAttribute(o);
	iTTextBox_InvalAll(iself); /* XXX */
}

SLIM_PRIVATE slim_bool
iTTextBoxField_MoveCaret(iTTextBox *o, slim_int in_dir)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	slim_int column, new_column, sstart, slen, dir;
	slim_char *s;
	slim_int len;

	SLIM_ENTER(TTextBoxField_MoveCaret);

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
			iTTextBox_SetSelectedRange(o, start, 0, dir);
			break;
		case SLIM_VK_RIGHT:
			iTTextBox_SetSelectedRange(o, end, 0, dir);
			break;
		default:
			return slim_false;
		}
		iTTextBox_UpdateAttribute(o);
		return slim_true;
	}

	column = new_column = iself->fColumnOfCaret;
	s = TAttributedString_Lock(&(SUPER(iself)->fAString));
	len = TAttributedString_Length(&(SUPER(iself)->fAString));

	switch(in_dir) {
	case SLIM_VK_LEFT:
		new_column = iTTextBox_PrevCaretPos(iself, s, len, column);
		if (new_column < 0) {
			new_column = 0;
		}
		if ((new_column > 0) && (new_column <= iself->fColumnOfTop)) {
			iTTextBoxField_StepScroll(iself, -1);
		}
		break;
	case SLIM_VK_RIGHT:
		if (column < len) {
			new_column = iTTextBox_NextCaretPos(iself, s, len, column);
		}
		if (iTTextBox_WidthSS(SUPER(iself), s + iself->fColumnOfTop, new_column - iself->fColumnOfTop) >= SUPER(iself)->fWidth) {
			iTTextBoxField_StepScroll(iself, 1);
		}
		break;
	case 0: /* SPECIAL: Invalidate Caret rect */ /* XXX Super ? */
		iTTextBox_InvalAll(iself); /* Ugh! Under construction */
		break;
	default:
		break;
	}

	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	if (column != new_column) {
		iself->fColumnOfCaret = new_column;
		iTTextBox_UpdateAttribute(o);
		return slim_true;
	}
	return slim_false;
}

SLIM_PRIVATE slim_int
iTTextBoxField_SeekCaretPos(iTTextBox *o, slim_int in_dir)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	slim_int column, new_column, sstart, slen, dir;
	slim_char *s;
	slim_int len;

	SLIM_ENTER(iTTextBoxField_SeekCaretPos);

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
			return start;
		case SLIM_VK_RIGHT:
			return end;
		default:
			break;
		}
	}

	column = new_column = iself->fColumnOfCaret;
	s = TAttributedString_Lock(&(SUPER(iself)->fAString));
	len = TAttributedString_Length(&(SUPER(iself)->fAString));

	switch(in_dir) {
	case SLIM_VK_LEFT:
		new_column = iTTextBox_PrevCaretPos(iself, s, len, column);
		if (new_column < 0) {
			new_column = 0;
		}
		break;
	case SLIM_VK_RIGHT:
		if (column < len) {
			new_column = iTTextBox_NextCaretPos(iself, s, len, column);
		}
		break;
	}

	TAttributedString_Unlock(&(SUPER(iself)->fAString));

	return new_column;
}

SLIM_PRIVATE slim_bool
iTTextBoxField_DoScroll(iTTextBox *iself, slim_int in_dx, slim_int in_dy)
{
	SLIM_ENTER(TTextBoxField_DoScroll);
	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxField_SetScrollPos(iTTextBox *iself, slim_int in_x, slim_int in_y)
{
	SLIM_ENTER(TTextBoxField_SetScrollPos);
	return slim_true;
}

SLIM_PRIVATE slim_int
iTTextBoxField_PageSize(iTTextBox *o)
{
	return 0;
}

SLIM_PRIVATE slim_bool
iTTextBoxField_EvPaint(iTTextBox *o, struct TEvent_ *in_event, slim_opaque in_g)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	slim_int x;
	TAttributedStringSegment seg;

	SLIM_ENTER(TTextBoxField_EvPaint);

	if (!iTTextBox_IsShowing(iself)) {
		return slim_true;
	}

	iTTextBox_CbFillBG(iself, in_g, slim_nil, slim_true);

	TAttributedString_SegmentBeginVisit(&(SUPER(iself)->fAString), &seg);
	TAttributedString_SegmentVisitOffset(&seg, iself->fColumnOfTop);
	x = 0;
	while (seg.fLength != 0) {
		slim_int *array, array_size;
		slim_char *s;
		slim_int i;

		s = &seg.fBuf[seg.fOffset];
		array = iTTextBox_NewWidthEachChars(iself, s, seg.fLength, &array_size);
		if (array) {
			for(i = 0; i <= array_size; i++) {
				if (x + array[i] >= SUPER(iself)->fWidth) {
					break;
				}
			}
			if (i > array_size) {
				i = array_size;
			}
			iTTextBox_DeleteWidthEachChars(iself, array);
		} else {
			i = array_size;
		}
		x += iTTextBox_DrawSS(SUPER(iself), in_g, x, 0, s, i, seg.fOffset, seg.fAttr);
		if (x > SUPER(iself)->fWidth) {
			break;
		}
		TAttributedString_SegmentVisitNext(&seg);
	}
	TAttributedString_SegmentEndVisit(&(SUPER(iself)->fAString), &seg);

	iTTextBox_DrawCaret(iself, in_g, iself->fColumnOfTop, iself->fColumnOfCaret, 0);
	return slim_true;
}

SLIM_PRIVATE slim_bool
iTTextBoxField_EvKeyDown(iTTextBox *o, struct TEvent_ *in_event)
{
	iTTextBoxField *iself = (iTTextBoxField*)o;
	slim_int key = in_event->fKeyChar;
	slim_int pos = iTTextBox_CaretPos(iself);

	SLIM_ENTER(TTextBoxField_EvKeyDown);
	switch (in_event->fKeyCode) {
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
		if (iTTextBox_MoveCaret(iself, in_event->fKeyCode)) {
			iTTextBox_InvalAll(iself);
		}
		return slim_true;
	case SLIM_VK_ENTER:
		return slim_false;
	case SLIM_VK_DELETE:
		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		}
		iTTextBox_EvKeyDown_DEL(iself);
		iTTextBox_InvalAll(iself);
		return slim_true;
	case SLIM_VK_BACK_SPACE: /* BS */
		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		}
		iTTextBox_EvKeyDown_BS(iself);
		iTTextBox_InvalAll(iself);
		return slim_true;
	}

	if (key != SLIM_CHAR_UNDEFINED) {
		slim_char tmp;

		if (iTTextBox_IsReadOnly(iself)) {
			return slim_true;
		}
		tmp = (slim_char)key;
		iTTextBox_InsertSS(iself, pos, &tmp, 1);
		iTTextBox_InvalAll(iself);
		return slim_true;
	}
	return slim_false;
}

slim_bool
iTTextBoxField_StepScroll(iTTextBoxField *iself, slim_int in_dir)
{
	slim_int length;
	slim_char *str;

	SLIM_ENTER(TTextBoxField_SetpScroll);
	str = TAttributedString_Lock(&(SUPER(iself)->fAString));
	length = TAttributedString_Length(&(SUPER(iself)->fAString));

	if (in_dir == -1) {
		iself->fColumnOfTop -= iself->fMinHStep;
		if (iself->fColumnOfTop < 0) {
			iself->fColumnOfTop = 0;
		}
		if (!iTTextBox_IsFirstByte(iself, str, length, iself->fColumnOfTop)) {
			iself->fColumnOfTop = iTTextBox_PrevCaretPos(iself, str, length, iself->fColumnOfTop);
		}
		if (iself->fColumnOfTop < 0) {
			iself->fColumnOfTop = 0;
		}
	} else if ( in_dir == 1) {
		iself->fColumnOfTop += iself->fMinHStep;
		if (!iTTextBox_IsFirstByte(iself, str, length, iself->fColumnOfTop)) {
			iself->fColumnOfTop = iTTextBox_NextCaretPos(iself, str, length, iself->fColumnOfTop);
		}
		if (iself->fColumnOfTop > length) {
			iself->fColumnOfTop = length;
		}
	}

	TAttributedString_Unlock(&(SUPER(iself)->fAString));
	return slim_true;
}

/* APIs */
void
iTTextBoxField_SetMinHStep(iTTextBoxField *iself, slim_int in_step)
{
	SLIM_ENTER(iTTextBoxField_SetMinHStep);
	iself->fMinHStep = in_step;
}

