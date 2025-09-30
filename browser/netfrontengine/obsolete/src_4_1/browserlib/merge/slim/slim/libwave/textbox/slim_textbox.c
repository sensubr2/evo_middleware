/*
	slim_textbox.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwave.h>

/* Class Variable */

/* temp temp */

/* function */

#define TextBox_New0(class)		((TTextBox)slim_handle_zeroalloc(class->fObjSize))
#define TTextBox_Delete0(self)	(slim_handle_free((slim_handle)(self)))

/* utility function */

/* API */

#if 0
void
TTextBox_GetBaseClass(slim_int in_type, TTextBoxClass *out_class)
{
	switch (in_type) {
	case SLIM_TEXTBOX_TYPE_AREA:
		*out_class = Slim_TextBox_Class_Area;
		break;
	case SLIM_TEXTBOX_TYPE_FIELD:
		*out_class = Slim_TextBox_Class_Field; /* XXX */
		break;
	default:
		*out_class = Slim_TextBox_Class_Area;
		break;
	}
}
#endif

TTextBox
TextBox_New(TTextBoxClass *in_class, TTextBoxCBT *in_cbt)
{
	TTextBox obj;
	iTTextBox *iobj;

	SLIM_ENTER(TextBox_New);
	obj = TextBox_New0(in_class);

	if (obj == slim_nil) {
		return slim_nil; /* FAILD : out of memory */
	}
	iobj = TTextBox_Lock(obj);
	iobj->fClass = in_class;
	iobj->fCBT = in_cbt;
	iobj->fSelectionStart = 0;
	iobj->fSelectionLength = 0;
	iobj->fSelectionDirection = SLIM_TEXTBOX_DIRECTION_RIGHT;
	iobj->fCurrentAttr = SLIM_TEXTBOX_ATTR_DEFAULT;
	iobj->fLimitLength = -1;
    if (!TAttributedString_Initialize(&(iobj->fAString))) {
        goto error_exit;
    }
	if (!TAttributedString_Initialize(&(iobj->fPasswordAString))) {
		TAttributedString_Finalize(&(iobj->fAString));
		goto error_exit;
	}

	if (iobj->fClass->fVFT.fConstructor != slim_nil) {
        if (!(iobj->fClass->fVFT.fConstructor)(iobj)) {
			TAttributedString_Finalize(&(iobj->fPasswordAString));
			TAttributedString_Finalize(&(iobj->fAString));
            goto error_exit;
        }
	}

	TTextBox_Unlock(obj);
	return obj;

error_exit:
    TTextBox_Unlock(obj);
    TTextBox_Delete0(obj);
    return slim_nil;
}

void
TTextBox_Delete(TTextBox self)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_Delete);

	iself = TTextBox_Lock(self);
	if (iself->fClass->fVFT.fDestructor != slim_nil) {
		(iself->fClass->fVFT.fDestructor)(iself);
	}
	TAttributedString_Finalize(&(iself->fPasswordAString));
	TAttributedString_Finalize(&(iself->fAString));
	TTextBox_Unlock(self);
	TTextBox_Delete0(self);
}

slim_int
TTextBox_Type(TTextBox self)
{
	iTTextBox *iself;
	slim_int result;
	SLIM_ENTER(TTextBox_Type);

	iself = TTextBox_Locate(self);
	result = iself->fClass->fType;
	TTextBox_Unlocate(self);

	return result;
}

void
TTextBox_SetCBT(TTextBox self, TTextBoxCBT *in_cbt)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetCBT);

	iself = TTextBox_Lock(self);
	iTTextBox_SetCBT(iself, in_cbt);
	TTextBox_Unlock(self);

	return;
}

void
TTextBox_GetCBT(TTextBox self, TTextBoxCBT *out_cbt)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_CBT);

	iself = TTextBox_Lock(self);
	iTTextBox_GetCBT(iself, out_cbt);
	TTextBox_Unlock(self);

	return;
}

slim_bool
TTextBox_SetCharSet(TTextBox self, slim_int in_charset)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_SetCharSet);

	iself = TTextBox_Lock(self);
	result = iTTextBox_SetCharSet(iself, in_charset);
	TTextBox_Unlock(self);

	return result;
}

slim_int
TTextBox_CharSet(TTextBox self)
{
	iTTextBox *iself;
	slim_int result;

	SLIM_ENTER(TTextBox_SetCharSet);

	iself = TTextBox_Lock(self);
	result = iTTextBox_CharSet(iself);
	TTextBox_Unlock(self);

	return result;
}

void
TTextBox_SetEchoChar(TTextBox self, slim_int in_echochar)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetEchoChar);

	iself = TTextBox_Lock(self);
	iTTextBox_SetEchoChar(iself, in_echochar);
	TTextBox_Unlock(self);

	return;
}

slim_int
TTextBox_EchoChar(TTextBox self)
{
	iTTextBox *iself;
	slim_int result;

	SLIM_ENTER(TTextBox_SetEchoChar);

	iself = TTextBox_Lock(self);
	result = iTTextBox_EchoChar(iself);
	TTextBox_Unlock(self);

	return result;
}

void
TTextBox_SetCS(TTextBox self, slim_char *in_s)
{
	SLIM_ENTER(TTextBox_SetCS);

	TTextBox_SetSS(self, in_s, slim_strlen(in_s));
}

void
TTextBox_SetTS(TTextBox self, TString in_s)
{
	SLIM_ENTER(TTextBox_SetTS);

	TTextBox_SetCS(self, TString_Lock(in_s));
	TString_Unlock(in_s);
}

void
TTextBox_SetFS(TTextBox self, TFixedString in_s)
{
	SLIM_ENTER(TTextBox_SetFS);

	TTextBox_SetSS(self, TFixedString_Lock(in_s), TFixedString_Length(in_s));
	TFixedString_Unlock(in_s);
}

void
TTextBox_SetSS(TTextBox self, slim_char *in_s, slim_int in_len)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetSS);

	iself = TTextBox_Lock(self);

	iTTextBox_SetSS(iself, in_s, in_len);
	TTextBox_Unlock(self);
}

slim_bool
TTextBox_InsertCS(TTextBox self, slim_int in_pos, slim_char *in_s)
{
	SLIM_ENTER(TTextBox_InsertCS);

	return TTextBox_InsertSS(self, in_pos, in_s, slim_strlen(in_s));
}

slim_bool
TTextBox_InsertTS(TTextBox self, slim_int in_pos, TString in_s)
{
	slim_bool ret;
	SLIM_ENTER(TTextBox_InsertTS);

	ret = TTextBox_InsertCS(self, in_pos, TString_Lock(in_s));
	TString_Unlock(in_s);

	return ret;
}

slim_bool
TTextBox_InsertFS(TTextBox self, slim_int in_pos, TFixedString in_s)
{
	slim_bool ret;
	SLIM_ENTER(TTextBox_InsertFS);

	ret = TTextBox_InsertSS(self, in_pos, TFixedString_Lock(in_s), TFixedString_Length(in_s));
	TFixedString_Unlock(in_s);

	return ret;
}

slim_bool
TTextBox_InsertSS(TTextBox self, slim_int in_pos, slim_char *in_s, slim_int in_len)
{
	slim_bool ret;
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetSS);

	iself = TTextBox_Lock(self);

	ret = iTTextBox_InsertSS(iself, in_pos, in_s, in_len);
	TTextBox_Unlock(self);

	return ret;
}

void
TTextBox_SetWH(TTextBox self, slim_int in_width, slim_int in_height)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetXYWH);
	iself = TTextBox_Lock(self);

	iTTextBox_SetWH(iself, in_width, in_height);
	TTextBox_Unlock(self);
}


void
TTextBox_Resize(TTextBox self, slim_int in_width, slim_int in_height)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_Resize);

	iself = TTextBox_Lock(self);

	iTTextBox_Resize(iself, in_width, in_height);
	TTextBox_Unlock(self);
}

TString
TTextBox_TString(TTextBox self)
{
	iTTextBox *iself;
	TString result;

	SLIM_ENTER(TTextBox_SetSS);

	iself = TTextBox_Lock(self);

	result = iTTextBox_TString(iself);
	TTextBox_Unlock(self);

	return result;
}

slim_int
TTextBox_Length(TTextBox self)
{
	iTTextBox *iself;
	slim_int result;

	SLIM_ENTER(TTextBox_Length);

	iself = TTextBox_Lock(self);

	result = iTTextBox_Length(iself);
	TTextBox_Unlock(self);

	return result;
}

slim_bool
TTextBox_SetSelectedRange(TTextBox self, slim_int in_start, slim_int in_len, slim_int in_caret_dir)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_SetSelectedRange);

	iself = TTextBox_Lock(self);
	result = iTTextBox_SetSelectedRange(iself, in_start, in_len, in_caret_dir);
	TTextBox_Unlock(self);

	return result;
}

slim_bool
TTextBox_SelectedRange(TTextBox self, slim_int *out_start, slim_int *out_len, slim_int *out_caret_dir)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_SelectedRange);

	iself = TTextBox_Lock(self);
	result = iTTextBox_SelectedRange(iself, out_start, out_len, out_caret_dir);
	TTextBox_Unlock(self);

	return result;
}

slim_bool
TTextBox_ReplaceSS(TTextBox self, slim_int in_start, slim_int in_len, slim_char *in_str, slim_int in_strlen)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_ReplaceSS);

	iself = TTextBox_Lock(self);
	result = iTTextBox_ReplaceSS(iself, in_start, in_len, in_str, in_strlen);
	TTextBox_Unlock(self);

	return result;
}

void
TTextBox_Show(TTextBox self)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_Show);
	iself = TTextBox_Lock(self);

	iTTextBox_Show(iself);
	TTextBox_Unlock(self);
}

void
TTextBox_Hide(TTextBox self)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_Hide);
	iself = TTextBox_Lock(self);

	iTTextBox_Hide(iself);
	TTextBox_Unlock(self);
}

slim_bool
TTextBox_CaretPos(TTextBox self)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_Hide);
	iself = TTextBox_Lock(self);
	result = iTTextBox_CaretPos(iself);
	TTextBox_Unlock(self);
	return result;
}

slim_bool
TTextBox_IsShowing(TTextBox self)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_IsShowing);
	iself = TTextBox_Lock(self);

	result = iTTextBox_IsShowing(iself);
	TTextBox_Unlock(self);

	return result;
}

void
TTextBox_ReadOnly(TTextBox self, slim_bool in_flag)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_ReadOnly);
	iself = TTextBox_Locate(self);
	iTTextBox_ReadOnly(iself, in_flag);
	TTextBox_Unlocate(self);
}

slim_bool
TTextBox_IsReadOnly(TTextBox self)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_IsReadOnly);
	iself = TTextBox_Locate(self);
	result = iTTextBox_IsReadOnly(iself);
	TTextBox_Unlocate(self);

	return result;
}

void
TTextBox_IgnoreEnter(TTextBox self, slim_bool in_flag)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_IgnoreEnter);
	iself = TTextBox_Locate(self);
	iTTextBox_IgnoreEnter(iself, in_flag);
	TTextBox_Unlocate(self);
}

slim_bool
TTextBox_IsIgnoreEnter(TTextBox self)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_IsIgnoreEnter);
	iself = TTextBox_Locate(self);
	result = iTTextBox_IsIgnoreEnter(iself);
	TTextBox_Unlocate(self);

	return result;
}

void
TTextBox_AutoCropString(TTextBox self, slim_bool in_flag)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_AutoCropString);
	iself = TTextBox_Locate(self);
	iTTextBox_AutoCropString(iself, in_flag);
	TTextBox_Unlocate(self);
}

slim_bool
TTextBox_IsAutoCropString(TTextBox self)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_IsAutoCropString);
	iself = TTextBox_Locate(self);
	result = iTTextBox_IsAutoCropString(iself);
	TTextBox_Unlocate(self);

	return result;
}

void
TTextBox_SetFontMetrics(TTextBox self, TFontMetrics *in_met)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetFontMetrics);
	iself = TTextBox_Lock(self);

	iTTextBox_SetFontMetrics(iself, in_met);

	TTextBox_Unlock(self);
}

void
TTextBox_SetLimitLength(TTextBox self, slim_int in_limit)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetLimitLength);
	iself = TTextBox_Locate(self);
	iTTextBoxSuper_SetLimitLength(iself, in_limit);
	TTextBox_Unlocate(self);
}

slim_int
TTextBox_LimitLength(TTextBox self)
{
	iTTextBox *iself;
	slim_int length;

	SLIM_ENTER(TTextBox_LimitLength);
	iself = TTextBox_Locate(self);
	length = iTTextBoxSuper_LimitLength(iself);
	TTextBox_Unlocate(self);
	return length;
}

slim_bool
TTextBox_MoveCaret(TTextBox self, slim_int in_dir)
{
	iTTextBox *iself;
	slim_bool result;

	SLIM_ENTER(TTextBox_MoveCaret);
	iself = TTextBox_Lock(self);

	result = iTTextBox_MoveCaret(iself, in_dir);
	TTextBox_Unlock(self);

	return result;
}

slim_int
TTextBox_SeekCaretPos(TTextBox self, slim_int in_dir)
{
	iTTextBox *iself;
	slim_int result;

	SLIM_ENTER(TTextBox_SeekCaret);
	iself = TTextBox_Lock(self);

	result = iTTextBox_SeekCaretPos(iself, in_dir);
	TTextBox_Unlock(self);

	return result;
}

void
TTextBox_SetAttribute(TTextBox self, TTextBoxAttr in_attr)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetAttribute);
	iself = TTextBox_Lock(self);

	iTTextBox_SetAttribute(iself, in_attr);
	TTextBox_Unlock(self);
}

void
TTextBox_SetTextAttribute(TTextBox self, slim_int in_start, slim_int in_length, TTextBoxAttr in_attr, TTextBoxAttr in_mask)
{
	iTTextBox *iself;

	SLIM_ENTER(TTextBox_SetTextAttribute);
	iself = TTextBox_Lock(self);

	iTTextBox_SetTextAttribute(iself, in_start, in_length, in_attr, in_mask);
	TTextBox_Unlock(self);
}

TTextBoxAttr
TTextBox_Attribute(TTextBox self)
{
	iTTextBox *iself;
	TTextBoxAttr attr;

	SLIM_ENTER(TTextBox_Attribute);
	iself = TTextBox_Lock(self);

	attr = iTTextBox_Attribute(iself);
	TTextBox_Unlock(self);

	return attr;
}

TTextBoxAttr
TTextBox_TextAttribute(TTextBox self, slim_int in_pos, slim_int *out_start, slim_int *out_len)
{
	iTTextBox *iself;
	TTextBoxAttr attr;

	SLIM_ENTER(TTextBox_TextAttribute);
	iself = TTextBox_Lock(self);

	attr = iTTextBox_TextAttribute(iself, in_pos, out_start, out_len);
	TTextBox_Unlock(self);

	return attr;
}

slim_bool
TTextBox_SendEvent(TTextBox self, struct TEvent_ *in_event)
{
	iTTextBox *iself;
	slim_bool ret;

	SLIM_ENTER(TTextBox_SendEvent);
	iself = TTextBox_Lock(self);

	ret = iTTextBox_CbSendEvent(iself, in_event);
	TTextBox_Unlock(self);

	return ret;
}

slim_bool TTextBox_EvPaint(TTextBox self, struct TEvent_ *in_ev, slim_opaque in_g)
{
	iTTextBox *iself;
	slim_bool ret;

	SLIM_ENTER(TTextBox_EvPaint);
	iself = TTextBox_Lock(self);
	ret = iTTextBox_EvPaint(iself, in_ev, in_g);
	TTextBox_Unlock(self);

	return ret;
}

slim_bool TTextBox_EvKeyDown(TTextBox self, struct TEvent_ *in_ev)
{
	iTTextBox *iself;
	slim_bool ret;

	SLIM_ENTER(TTextBox_EvKeyDown);
#if 0
	switch (TextBoxTSM_Mode()) {
	case SLIM_TSM_MODE_ON:
		if (TextBoxTSM_CbKeyDown(in_ev)) {
			return slim_true;
		}
		break;
	case SLIM_TSM_MODE_OFF:
		if (in_ev->fKeyCode == SLIM_VK_KANJI) { /* XXX ??? */
			if (TextBoxTSM_CbOn(self)) {
				return slim_true;
			}
		}
		break;
	default:
		break;
	}
#endif
	iself = TTextBox_Lock(self);
	ret = iTTextBox_EvKeyDown(iself, in_ev);
	TTextBox_Unlock(self);

	return ret;
}

slim_bool
TTextBox_InsertAS(TTextBox self, slim_int in_pos, TAttributedString *in_as)
{
	iTTextBox *iself;
	slim_bool result;
	SLIM_ENTER(iTTextBox_InsertAS);

	iself = TTextBox_Lock(self);
	result = iTTextBox_InsertAS(iself, in_pos, in_as);
	TTextBox_Unlock(self);
	return result;
}


/* Super Method */

/**
 * @param in_pos    position based on character
 * @param in_les    character num in selected range from in_pos
 * @param out_pos   position based on bytes
 * @param out_len   byte length in selected range from out_pos
 */
static void
iTTextBoxSuper_PrepareForUpdateString(iTTextBox *iself, slim_int in_pos, slim_int in_len, slim_int *out_pos, slim_int *out_len)
{
	slim_char *s;
	slim_int i, pos, len, clen, slen, charset, remain, length;

	SLIM_ENTER(iTTextBoxSuper_PrepareForUpdateString);

	if (iself->fEchoChar == 0) {
		return;
	}

#ifdef SLIM_CONFIG_DEBUG
	{
		/* Currently, fAString must be the echo string. */
		s = TAttributedString_Lock(&iself->fAString);
		len = TAttributedString_Length(&iself->fAString);
		for (i = 0; i < len; i++) {
			SLIM_ASSERT((slim_int)s[i] == iself->fEchoChar);
		}
		TAttributedString_Unlock(&iself->fAString);
	}
#endif

	/* Copy fPasswordAString(= real string) to fAString. */
	len = TAttributedString_Length(&iself->fAString);
	if (len > 0) {
		TAttributedString_Splice(&iself->fAString, 0, len);
	}
	TAttributedString_InsertAS(&iself->fAString, 0, &iself->fPasswordAString);

	if (out_pos || out_len) {
		/* Calculate position and length based on bytes from in_pos based on character. */
		charset = iTTextBox_CharSet(iself);
		s = TAttributedString_Lock(&iself->fAString);
		slen = TAttributedString_Length(&iself->fAString);

		pos = 0;
		remain = slen;
		for (i = 0; i < in_pos && remain > 0; i++) {
			clen = slim_i18n_charlen(s, remain, charset);
			if (clen <= 0) {
				break;
			}
			s += clen;
			remain -= clen;
			pos += clen;
		}
		len = 0;
		if (out_len) {
			length = SLIM_MIN(in_pos + in_len, slen);
			for (i = in_pos; i < length && remain > 0; i++) {
				clen = slim_i18n_charlen(s, remain, charset);
				if (clen <= 0) {
					break;
				}
				s += clen;
				remain -= clen;
				len += clen;
			}
		}
		TAttributedString_Unlock(&iself->fAString);
		SLIM_ASSERT(pos <= slen);
		SLIM_ASSERT((pos + len) <= slen);
		if (out_pos) {
			*out_pos = pos;
		}
		if (out_len) {
			*out_len = len;
		}
	}
}

static slim_int
iTTextBoxSuper_UpdatePasswordString(iTTextBox *iself)
{
	TI18NString i18nstr;
	slim_int len;
	slim_int chars;
	TString echo;
	slim_char *buf;

	SLIM_ENTER(iTTextBoxSuper_UpdatePasswordString);

	if (iself->fEchoChar == 0) {
		return SLIM_E_GENERIC;
	}

	/* Currently, fAString is the real string. To begin with, copy fAString to fPasswordAString. */
	len = TAttributedString_Length(&iself->fPasswordAString);
	if (len > 0) {
		TAttributedString_Splice(&iself->fPasswordAString, 0, len);
	}
	len = TAttributedString_Length(&iself->fAString);
	TAttributedString_InsertAS(&iself->fPasswordAString, 0, &iself->fAString);

	/* Count up the number of character. Number of '*' is not bytes of string, but number of characters. */
	TI18NString_Init(&i18nstr, TAttributedString_Lock(&iself->fAString), len, iTTextBox_CharSet(iself));
	TAttributedString_Unlock(&iself->fAString);
	chars = TI18NString_Chars(&i18nstr);
	if (chars < 0) {
		TAttributedString_SetSS(&iself->fAString, SLIM_T(""), 0, SLIM_STRING_ATTRIBUTE_DEFAULT);
		return SLIM_E_GENERIC;
	}

	/* Make echo string. */
	/* Ugh!: Support inheritance of attribute... */
	echo = String_NewSS(slim_nil, chars);
	if (echo == slim_nil) {
		TAttributedString_SetSS(&iself->fAString, SLIM_T(""), 0, SLIM_STRING_ATTRIBUTE_DEFAULT);
		return SLIM_E_NOMEM;
	}
	buf = TString_Lock(echo);
	slim_memset(buf, iself->fEchoChar, chars);
	buf[chars] = SLIM_C('\0');
	TString_Unlock(echo);
	TAttributedString_SetTS(&iself->fAString, echo, SLIM_STRING_ATTRIBUTE_DEFAULT);
	TString_Delete(echo);

	return SLIM_E_OK;
}

void
iTTextBoxSuper_SetSS(iTTextBox *iself, slim_char *in_s, slim_int in_len)
{
	SLIM_ENTER(TTextBoxSuper_SetSS);

	if (iself->fEchoChar != 0) {
		iTTextBoxSuper_PrepareForUpdateString(iself, 0, 0, slim_nil, slim_nil);
	}
	if (iself->fLimitLength >= 0 && (iself->fFlag & SLIM_TEXTBOX_FLAG_AUTOCROP)) {
		if (in_len > iself->fLimitLength) {
			iTTextBox_CbNotify(iself, SLIM_TEXTBOX_ST_ERR_LIMIT, 0);
			in_len = CharSet_ChopString(in_s, iself->fLimitLength, iTTextBox_CharSet(iself));
		}
	}
	TAttributedString_SetSS(&(iself->fAString), in_s, in_len, iself->fCurrentAttr);
	if (iself->fEchoChar != 0) {
		iTTextBoxSuper_UpdatePasswordString(iself);
	}
}

slim_int
iTTextBoxSuper_InsertSS(iTTextBox *iself, slim_int in_pos, slim_char *in_str, slim_int in_len)
{
	slim_int ret;
	slim_int result = SLIM_E_OK;
	SLIM_ENTER(TTextBoxSuper_InsertSS);

	if (iself->fEchoChar != 0) {
		iTTextBoxSuper_PrepareForUpdateString(iself, in_pos, in_len, &in_pos, slim_nil);
	}
	if (in_pos < 0 && iself->fSelectionLength > 0) {
		slim_int start, end;
		switch (iself->fSelectionDirection) {
		case SLIM_TEXTBOX_DIRECTION_LEFT:
			start = iself->fSelectionStart - iself->fSelectionLength;
			end = iself->fSelectionStart;
			if (start < 0)
				start = 0;
			break;
		case SLIM_TEXTBOX_DIRECTION_RIGHT:
		default:
			start = iself->fSelectionStart;
			end = iself->fSelectionStart + iself->fSelectionLength;
			break;
		}
		TAttributedString_Splice(&(iself->fAString), start, end - start);
		iTTextBoxSuper_SetSelectedRange(iself, start, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		in_pos = iTTextBox_CaretPos(iself);
	}
	if (iself->fLimitLength >= 0 && (iself->fFlag & SLIM_TEXTBOX_FLAG_AUTOCROP)) {
		slim_int slen = TAttributedString_Length(&(iself->fAString));
		if ((slen + in_len) > iself->fLimitLength) {
			iTTextBox_CbNotify(iself, SLIM_TEXTBOX_ST_ERR_LIMIT, 0);
			in_len = iself->fLimitLength - slen;
			if (in_len < 0) {
				if (iself->fEchoChar != 0) {
					iTTextBoxSuper_UpdatePasswordString(iself);
				}
				return SLIM_E_GENERIC;
			}
			in_len = CharSet_ChopString(in_str, in_len, iTTextBox_CharSet(iself));
		}
	}
	ret = TAttributedString_InsertSS(&(iself->fAString), in_pos, in_str, in_len, iself->fCurrentAttr);
	if (iself->fEchoChar != 0) {
		result = iTTextBoxSuper_UpdatePasswordString(iself);
	}
	if (ret == 0 || result == SLIM_E_NOMEM) {
		iTTextBox_CbNotify(iself, SLIM_TEXTBOX_ST_ERR_MEMORY, 0);
		return SLIM_E_NOMEM;
	}
	return ret;
}

slim_int
iTTextBoxSuper_InsertASS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as, slim_int in_len)
{
	slim_int ret;
	slim_int len;
	slim_int result = SLIM_E_OK;
	SLIM_ENTER(TTextBoxSuper_InsertASS);

	if (iself->fEchoChar != 0) {
		iTTextBoxSuper_PrepareForUpdateString(iself, in_pos, in_len, &in_pos, slim_nil);
	}
	if (in_pos < 0 && iself->fSelectionLength > 0) {
		slim_int start, end;
		switch (iself->fSelectionDirection) {
		case SLIM_TEXTBOX_DIRECTION_LEFT:
			start = iself->fSelectionStart - iself->fSelectionLength;
			end = iself->fSelectionStart;
			if (start < 0)
				start = 0;
			break;
		case SLIM_TEXTBOX_DIRECTION_RIGHT:
		default:
			start = iself->fSelectionStart;
			end = iself->fSelectionStart + iself->fSelectionLength;
			break;
		}
		TAttributedString_Splice(&(iself->fAString), start, end - start);
		iTTextBoxSuper_SetSelectedRange(iself, start, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		in_pos = iTTextBox_CaretPos(iself);
	}
	len = SLIM_MIN(in_len, TAttributedString_Length(in_as));

	if (iself->fLimitLength >= 0 && (iself->fFlag & SLIM_TEXTBOX_FLAG_AUTOCROP)) {
		slim_char *s;
		slim_int slen = TAttributedString_Length(&(iself->fAString));
		if ((slen + len) > iself->fLimitLength) {
			iTTextBox_CbNotify(iself, SLIM_TEXTBOX_ST_ERR_LIMIT, 0);
			len = iself->fLimitLength - slen;
			if (len < 0) {
				if (iself->fEchoChar != 0) {
					iTTextBoxSuper_UpdatePasswordString(iself);
				}
				return SLIM_E_GENERIC;
			}
			s = TAttributedString_Lock(&(iself->fAString));
			len = CharSet_ChopString(s, len, iTTextBox_CharSet(iself));
			TAttributedString_Unlock(&(iself->fAString));
		}
	}
	ret = TAttributedString_InsertASS(&(iself->fAString), in_pos, in_as, len);
	if (iself->fEchoChar != 0) {
		result = iTTextBoxSuper_UpdatePasswordString(iself);
	}
	if (ret == 0 || result == SLIM_E_NOMEM) {
		iTTextBox_CbNotify(iself, SLIM_TEXTBOX_ST_ERR_MEMORY, 0);
		return SLIM_E_NOMEM;
	}
	return ret;
}

slim_int
iTTextBoxSuper_InsertAS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as)
{
	SLIM_ENTER(TTextBoxSuper_InsertAS);
	return iTTextBoxSuper_InsertASS(iself, in_pos, in_as, TAttributedString_Length(in_as));
}

void
iTTextBoxSuper_DeleteChars(iTTextBox *iself, slim_int in_pos, slim_int in_len)
{
	SLIM_ENTER(TTextBoxSuper_DeleteChars);
	if (iself->fEchoChar != 0) {
		iTTextBoxSuper_PrepareForUpdateString(iself, in_pos, in_len, &in_pos, &in_len);
	}
	TAttributedString_Splice(&(iself->fAString), in_pos, in_len);
	if (iself->fEchoChar != 0) {
		iTTextBoxSuper_UpdatePasswordString(iself);
	}
}

void
iTTextBoxSuper_Resize(iTTextBox *iself, slim_int in_width, slim_int in_height)
{
	iself->fWidth = in_width;
	iself->fHeight = in_height;
}

slim_int *
iTTextBoxSuper_NewWidthEachChars(iTTextBox *iself, slim_char *in_s, slim_int in_len, slim_int *out_maxlen)
{
	TFontMetrics *met;
	slim_int *array;
	slim_int max_len;
	TCharSetInfo *info;
	slim_int maxbyte;

	met = &(iself->fFontMetrics);
	info = CharSetInfo_IDToInfo(iTTextBox_CharSet(iself));

	maxbyte = info->fInfo[1];
	/* Ugh! fInfo[1] is maximum bytes, 0 means indeterminable */
	if(maxbyte == 0){
		if(info->fInfo[3] & SLIM_CHARSET_FLAG_USE_ISO2022)
			maxbyte = 8; /* Ugh! 3 + 2 + 3 */
		else
			maxbyte = 4;
	}
	max_len = (iself->fWidth / met->fMinWidth + 1) * maxbyte;
	if(in_len >= 0){
		max_len = SLIM_MIN(in_len, max_len);
	}

	array = slim_memory_alloc(sizeof(slim_int) * (max_len + 1));
	if (array) {
		iTTextBox_CbWidthEachChars(iself, in_s, max_len, array);
	}
	*out_maxlen = max_len;

	return array;
}

/* iTTextBoxSuper_DeleteWidthEachChars -> macro (textbox.h) */

void
iTTextBoxSuper_SetWH(iTTextBox *iself, slim_int in_width, slim_int in_height)
{
	SLIM_ENTER(iTTextBoxSuper_SetXYWH);

	iself->fWidth = in_width;
	iself->fHeight = in_height;
}

TString
iTTextBoxSuper_TString(iTTextBox *iself)
{
	TString s;

	SLIM_ENTER(iTTextBox_TString);

	if (iself->fEchoChar == 0) {
		s = TAttributedString_TString(&(iself->fAString));
	} else {
		s = TAttributedString_TString(&(iself->fPasswordAString));
	}
	return s;
}

slim_int
iTTextBoxSuper_Length(iTTextBox *iself)
{
	slim_int len;

	SLIM_ENTER(iTTextBox_Length);

	if (iself->fEchoChar == 0) {
		len = TAttributedString_Length(&(iself->fAString));
	} else {
		len = TAttributedString_Length(&(iself->fPasswordAString));
	}
	return len;
}

slim_bool
iTTextBoxSuper_SetSelectedRange(iTTextBox *iself, slim_int in_start, slim_int in_len, slim_int in_caret_dir)
{
	slim_int len;
	slim_bool update = slim_false;
	SLIM_ENTER(iTTextBox_SetSelectedRange);

	SLIM_ASSERT(in_start >= 0 && in_len >= 0);
	if (in_start < 0 || in_len < 0) {
		return slim_false;
	}
	len = TAttributedString_Length(&(iself->fAString));
	SLIM_ASSERT((in_start <= len && in_start + in_len <= len));
	if (in_start > len || in_start + in_len > len) {
		return slim_false;
	}
	if (in_caret_dir == SLIM_TEXTBOX_DIRECTION_LEFT && in_start < in_len) {
		return slim_false;
	}

	if (len == 0) {
		in_start = in_len = 0;
	}
	if (iself->fSelectionStart != in_start || iself->fSelectionLength != in_len || iself->fSelectionDirection != in_caret_dir)
		update = slim_true;
	iself->fSelectionStart = in_start;
	iself->fSelectionLength = in_len;
	iself->fSelectionDirection = in_caret_dir;
	switch (in_caret_dir) {
	case SLIM_TEXTBOX_DIRECTION_LEFT:
		iTTextBox_SetCaretPos(iself, in_start - in_len);
		break;
	case SLIM_TEXTBOX_DIRECTION_RIGHT:
	default:
		iTTextBox_SetCaretPos(iself, in_start + in_len);
		break;
	}
	if (update)
		iTTextBox_InvalAll(iself);
	return slim_true;
}

slim_bool
iTTextBoxSuper_SelectedRange(iTTextBox *iself, slim_int *out_start, slim_int *out_len, slim_int *out_caret_dir)
{
	SLIM_ENTER(iTTextBox_SelectedRange);

	*out_start = iself->fSelectionStart;
	*out_len = iself->fSelectionLength;
	*out_caret_dir = iself->fSelectionDirection;

	if (*out_len == 0) {
		/* If there is no selection, return caret position as selected range */
		*out_start = iTTextBox_CaretPos(iself);
		*out_len = 0;
	}
	return slim_true;
}

slim_bool
iTTextBoxSuper_ReplaceSS(iTTextBox *iself, slim_int in_start, slim_int in_len, slim_char *in_str, slim_int in_strlen)
{
	slim_bool result;
	SLIM_ENTER(iTTextBox_ReplaceSS);

	iTTextBox_DeleteChars(iself, in_start, in_len);
	result = slim_true;
	if (in_strlen > 0) {
		result = iTTextBox_InsertSS(iself, in_start, in_str, in_strlen);
	} else {
		iTTextBox_SetCaretPos(iself, in_start);
		iTTextBox_SetSelectedRange(iself, in_start, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
	}
	if (result) {
		/* Ugh! Invalidate less area. */
		iTTextBox_InvalAll(iself);
	}
	return result;
}

void
iTTextBoxSuper_Show(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_Show);
	iself->fFlag |= SLIM_TEXTBOX_FLAG_SHOWING;
}

void
iTTextBoxSuper_Hide(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_Hide);
	iself->fFlag &= ~SLIM_TEXTBOX_FLAG_SHOWING;
}

slim_bool
iTTextBoxSuper_IsShowing(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_IsShowing);
	return (slim_bool)(iself->fFlag & SLIM_TEXTBOX_FLAG_SHOWING);
}

void
iTTextBoxSuper_ReadOnly(iTTextBox *iself, slim_bool in_flag)
{
	SLIM_ENTER(iTTextBoxSuper_ReadOnly);
	if (in_flag) {
		iself->fFlag |= SLIM_TEXTBOX_FLAG_READONLY;
	} else {
		iself->fFlag &= ~SLIM_TEXTBOX_FLAG_READONLY;
	}
}

slim_bool
iTTextBoxSuper_IsReadOnly(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_IsReadOnly);
	return (slim_bool)(iself->fFlag & SLIM_TEXTBOX_FLAG_READONLY);
}

void
iTTextBoxSuper_IgnoreEnter(iTTextBox *iself, slim_bool in_flag)
{
	SLIM_ENTER(iTTextBoxSuper_IgnoreEnter);
	if (in_flag) {
		iself->fFlag |= SLIM_TEXTBOX_FLAG_IGNORE_ENTER;
	} else {
		iself->fFlag &= ~SLIM_TEXTBOX_FLAG_IGNORE_ENTER;
	}
}

slim_bool
iTTextBoxSuper_IsIgnoreEnter(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_IsIgnoreEnter);
	return (slim_bool)(iself->fFlag & SLIM_TEXTBOX_FLAG_IGNORE_ENTER);
}

void
iTTextBoxSuper_AutoCropString(iTTextBox *iself, slim_bool in_flag)
{
	SLIM_ENTER(iTTextBoxSuper_AutoCropString);
	if (in_flag) {
		iself->fFlag |= SLIM_TEXTBOX_FLAG_AUTOCROP;
	} else {
		iself->fFlag &= ~SLIM_TEXTBOX_FLAG_AUTOCROP;
	}
}

slim_bool
iTTextBoxSuper_IsAutoCropString(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_IsAutoCropString);
	return (slim_bool)(iself->fFlag & SLIM_TEXTBOX_FLAG_AUTOCROP);
}

void
iTTextBoxSuper_SetFontMetrics(iTTextBox *iself, TFontMetrics *in_met)
{
	SLIM_ENTER(iTTextBoxSuper_SetFontMetrics);
	iself->fFontMetrics = *in_met;
}

slim_int
iTTextBoxSuper_EchoChar(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_EchoChar);
	return iself->fEchoChar;
}

void
iTTextBoxSuper_SetEchoChar(iTTextBox *iself, slim_int in_echochar)
{
	slim_int old_echo;
	slim_int len;
	slim_bool update = slim_false;

	SLIM_ENTER(iTTextBoxSuper_SetEchoChar);

	old_echo = iself->fEchoChar;
	if (old_echo == 0 && in_echochar != 0) {
		/* Normal style --> Password style */
		iself->fEchoChar = in_echochar;
		iTTextBoxSuper_UpdatePasswordString(iself);
		update = slim_true;
	} else if (old_echo != 0 && in_echochar == 0) {
		/* Password style --> Normal style */
		iTTextBoxSuper_PrepareForUpdateString(iself, 0, 0, slim_nil, slim_nil);
		len = TAttributedString_Length(&iself->fPasswordAString);
		if (len > 0) {
			TAttributedString_Splice(&iself->fPasswordAString, 0, len);
		}
		iself->fEchoChar = in_echochar;
		update = slim_true;
	} else if (old_echo != 0 && in_echochar != 0 && old_echo != in_echochar) {
		/* Echo char changed. */
		iself->fEchoChar = in_echochar;
		update = slim_true;
	}
	if (update) {
		iTTextBox_InvalAll(iself);
	}
}

void
iTTextBoxSuper_SetAttribute(iTTextBox *iself, TTextBoxAttr in_attr)
{
	SLIM_ENTER(iTTextBoxSuper_SetAttribute);
	iself->fCurrentAttr = in_attr;
}

void
iTTextBoxSuper_SetTextAttribute(iTTextBox *iself, slim_int in_start, slim_int in_length, TTextBoxAttr in_attr, TTextBoxAttr in_mask)
{
	SLIM_ENTER(iTTextBoxSuper_SetTextAttribute);
	TAttributedString_OverrideAttribute(&(iself->fAString), in_start, in_length, in_attr, in_mask);
}

TTextBoxAttr
iTTextBoxSuper_Attribute(iTTextBox *iself)
{
	SLIM_ENTER(iTTextBoxSuper_Attribute);
	return iself->fCurrentAttr;
}

TTextBoxAttr
iTTextBoxSuper_TextAttribute(iTTextBox *iself, slim_int in_pos, slim_int *out_start, slim_int *out_len)
{
	SLIM_ENTER(iTTextBoxSuper_TextAttribute);
	return TAttributedString_AttributeSegment(&(iself->fAString), in_pos, out_start, out_len);
}

void
iTTextBoxSuper_UpdateAttribute(iTTextBox *iself)
{
	slim_int pos;
	TTextBoxAttr attr;
	SLIM_ENTER(iTTextBoxSuper_UpdateAttribute);

	pos = iTTextBox_CaretPos(iself);
	attr = TAttributedString_Attribute(&(iself->fAString), pos);
	iTTextBox_SetAttribute(iself, attr);
}

slim_int
iTTextBoxSuper_PrevCaretPos(iTTextBox *iself, slim_char *in_s, slim_int in_len, slim_int in_pos)
{
	slim_int old_pos, new_pos;
	SLIM_ENTER(iTTextBoxSuper_PrevCaretPos);

	if (in_len <= 0) {
		return -1;
	}
	if (in_pos == 0) {
		return -1;
	}

	old_pos = 0;
	while (slim_true) {
		new_pos = iTTextBox_NextCaretPos(iself, in_s, in_len, old_pos);
		if ((new_pos >= in_pos) || (new_pos == -1)) {
			return old_pos;
		}
		old_pos = new_pos;
	}
}

void
iTTextBoxSuper_InvalAll(iTTextBox *iself)
{
	TRect rect;
	SLIM_ENTER(iTTextBoxSuper_InvalAll);

	TRect_SetXYWH(&rect, 0, 0, iself->fWidth, iself->fHeight);
	iTTextBox_CbInvalRect(iself, &rect);
	return;
}

slim_bool
iTTextBoxSuper_IsFirstByte(iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int in_pos)
{
	slim_int charset = iTTextBox_CharSet(iself);
	slim_int i, len;
	TI18NCharLenInfo chlen_info;
	SLIM_ENTER(iTTextBoxSuper_IsFirstByte);
	SLIM_ASSERT((0 <= in_pos) && (in_len == 0 || in_pos < in_len));

	if (in_pos == 0) {
		return slim_true;
	}
	TI18NCharLenInfo_Init(&chlen_info, charset);
	for (i = 0; i <= in_len; ) {
		if (i == in_pos) {
			return slim_true;
		}
		if (i > in_pos) {
			return slim_false;
		}
		if (i == (in_len - 1)) {
			return slim_true;
		}
		len = slim_i18n_fastcharlen(in_str + i, in_len - i, &chlen_info); 
		if(len == 0)
			break; /* Ugh! */
		i += SLIM_ABS(len);
	}
	SLIM_ASSERT(slim_false);
	return slim_true; /* XXX */
}

slim_int
iTTextBoxSuper_NextCaretPos(iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int in_pos)
{
	slim_int pos;
	SLIM_ENTER(iTTextBoxSuper_NextCaretPos);
	if (in_pos >= in_len) {
		return -1; /* XXX ? */
	}

	pos = in_pos + 1;
	while (pos < in_len) {
		if (iTTextBox_IsFirstByte(iself, in_str, in_len, pos)) {
			break;
		}
		pos ++;
	}
	return pos; /* possible pos == in_len */
}

slim_int
iTTextBoxSuper_NextLFPos(iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int in_pos)
{
	slim_int charset = iTTextBox_CharSet(iself);
	slim_int ret;
	slim_split_ss ss[2];

	SLIM_ENTER(iTTextBoxSuper_NextLFPos);
	if (in_pos > in_len) {
		return -1;
	}
	if (in_pos == in_len) {
		return in_pos;
	}

	SLIM_SPLIT_SS_SET(ss[0], in_str + in_pos, in_len - in_pos);
	ret = CharSet_SplBefore_Char(ss, SLIM_C('\012'), charset);
	if (ret == -1) {
		/* not found */
		return (in_len - in_pos);
	}
	return ss[1].len;
}

void
iTTextBoxSuper_DrawCaret(iTTextBox *iself, slim_opaque in_g, slim_int in_start, slim_int in_caret, slim_int in_y)
{
	TRect crect;
	slim_int sx;
	slim_char *str;

	SLIM_ENTER(TTextBoxArea_DrawCaret);

	str = TAttributedString_Lock(&(iself->fAString));
	sx = iTTextBox_WidthSS(iself, str + in_start, in_caret - in_start);

	TRect_SetXYWH(&crect, sx, in_y, 0, iself->fFontMetrics.fHeight);
	iTTextBox_CbDrawCaret(iself, in_g, &crect, str + in_caret);
	TAttributedString_Unlock(&(iself->fAString));
}

slim_bool
iTTextBoxSuper_EvKeyDown_DEL(iTTextBox *iself)
{
	slim_bool ret = slim_false;
	slim_int old_pos, new_pos;
	
	SLIM_ENTER(TTextBoxArea_EvKeyDown_DEL);

	if (iself->fSelectionLength > 0) {
		switch (iself->fSelectionDirection) {
		case SLIM_TEXTBOX_DIRECTION_LEFT:
			old_pos = iself->fSelectionStart - iself->fSelectionLength;
			new_pos = iself->fSelectionStart;
			if (old_pos < 0) {
				old_pos = 0;
			}
			break;
		case SLIM_TEXTBOX_DIRECTION_RIGHT:
		default:
			old_pos = iself->fSelectionStart;
			new_pos = iself->fSelectionStart + iself->fSelectionLength;
			break;
		}
	} else {
		old_pos = iTTextBox_CaretPos(iself);
		iTTextBox_MoveCaret(iself, SLIM_VK_RIGHT);
		new_pos = iTTextBox_CaretPos(iself);
	}
	if (old_pos != new_pos) {
		iTTextBox_DeleteChars(iself, old_pos, new_pos - old_pos);
		iTTextBox_SetCaretPos(iself, old_pos);
		iTTextBox_SetSelectedRange(iself, old_pos, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		ret = slim_true;
	}
	return ret;
}

slim_bool
iTTextBoxSuper_EvKeyDown_BS(iTTextBox *iself)
{
	slim_bool ret = slim_false;
	slim_int old_pos, new_pos;
	TTextBoxAttr attr;
	
	SLIM_ENTER(TTextBoxArea_EvKeyDown_BS);

	if (iself->fSelectionLength > 0) {
		switch (iself->fSelectionDirection) {
		case SLIM_TEXTBOX_DIRECTION_LEFT:
			old_pos = iself->fSelectionStart;
			new_pos = iself->fSelectionStart - iself->fSelectionLength;
			if (new_pos < 0) {
				new_pos = 0;
			}
			break;
		case SLIM_TEXTBOX_DIRECTION_RIGHT:
		default:
			old_pos = iself->fSelectionStart + iself->fSelectionLength;
			new_pos = iself->fSelectionStart;
			break;
		}
	} else {
		old_pos = iTTextBox_CaretPos(iself);
		iTTextBox_MoveCaret(iself, SLIM_VK_LEFT);
		new_pos = iTTextBox_CaretPos(iself);
	}

	if (old_pos != new_pos) {
		attr = iTTextBox_TextAttribute(iself, new_pos, slim_nil, slim_nil);
		iTTextBox_DeleteChars(iself, new_pos, old_pos - new_pos);
		iTTextBox_SetCaretPos(iself, new_pos);
		iTTextBox_SetSelectedRange(iself, new_pos, 0, SLIM_TEXTBOX_DIRECTION_RIGHT);
		iTTextBox_SetAttribute(iself, attr);
		ret = slim_true;
	}
	return ret;
}

slim_int
iTTextBoxSuper_DrawSS(iTTextBox *iself, slim_opaque in_g, slim_int in_x, slim_int in_y, 
					  slim_char *in_s, slim_int in_len, slim_int in_offset, TTextBoxAttr in_attr)
{
	slim_bool selected;

	selected = slim_false;
	if (iself->fSelectionLength) {
		slim_int ret, len1, len2, len3;
		if (in_offset < iself->fSelectionStart) {
			if (in_offset + in_len > iself->fSelectionStart) {
				if (in_offset + in_len < iself->fSelectionStart + iself->fSelectionLength) {
					/* split to two */
					len1 = iself->fSelectionStart - in_offset;
					len2 = in_len - len1;
					ret = iTTextBoxSuper_DrawSS(iself, in_g, in_x, in_y, in_s, len1, in_offset, in_attr);
					ret += iTTextBoxSuper_DrawSS(iself, in_g, in_x + ret, in_y, in_s + len1, len2, in_offset + len1, in_attr);
					return ret;
				} else {
					/* three */
					len1 = iself->fSelectionStart - in_offset;
					len2 = iself->fSelectionLength;
					len3 = in_len - (len2 + len1);

					ret = iTTextBoxSuper_DrawSS(iself, in_g, in_x, in_y, in_s, len1, in_offset, in_attr);
					ret += iTTextBoxSuper_DrawSS(iself, in_g, in_x + ret, in_y, in_s + len1, len2, in_offset + len1, in_attr);
					ret += iTTextBoxSuper_DrawSS(iself, in_g, in_x + ret, in_y, in_s + len1 + len2, len3, in_offset + len1 + len2, in_attr);

					return ret;
				}
			}
		} else /* if (in_offset >= iself->fSelectionStart) */ {
			if (in_offset < iself->fSelectionStart + iself->fSelectionLength) {
				if (in_offset + in_len <= iself->fSelectionStart + iself->fSelectionLength) {
					selected = slim_true;
				} else {
					/* split to three */
					len1 = (iself->fSelectionStart + iself->fSelectionLength) - in_offset;
					len2 = in_len - len1;
					ret = iTTextBoxSuper_DrawSS(iself, in_g, in_x, in_y, in_s, len1, in_offset, in_attr);
					ret += iTTextBoxSuper_DrawSS(iself, in_g, in_x + ret, in_y, in_s + len1, len2, in_offset + len1, in_attr);
					return ret;
				}
			}
		}
	}
	return iTTextBox_CbDrawSS(iself, in_g, in_x, in_y, in_s, in_len, in_attr, selected);
}

slim_int
iTTextBox_WidthEachChars(iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int *out_array)
{
	if (iself->fEchoChar == 0) {
		return iTTextBox_CbWidthEachChars(iself, in_str, in_len, out_array);
	} else {
		slim_char buf[64];
		slim_int i, j, offset = 0, len;

		for (i = 0; (i < 64) && (i < in_len); i++) {
			buf[i] = (slim_char)iself->fEchoChar;
		}

		if (in_len <= 64) {
			return iTTextBox_CbWidthEachChars(iself, buf, in_len, out_array);
		} else {
			offset = iTTextBox_CbWidthEachChars(iself, buf, 64, out_array);			
			if (out_array == slim_nil) {
				return offset * (in_len / 64) + iTTextBox_CbWidthEachChars(iself, buf, (in_len % 64), slim_nil);
			}
			j = 1;
			for (j = 1, len = in_len; len > 0; j++, len-= 64) {
				for (i = 0; i < SLIM_MIN(64, len); i++) {
					out_array[ 64 * j + i ] = out_array[ i ] + offset * j;
				}
			}
			return out_array[in_len];
		}
	}
}

slim_int
iTTextBoxSuper_WidthSS(iTTextBox *iself, slim_char *in_s, slim_int in_len)
{
	if (iself->fEchoChar == 0) {
		return iTTextBox_CbWidthSS(iself, in_s, in_len);
	} else {
		slim_char buf[3];
		slim_int ew[3 + 1];

		buf[0] = buf[1] = buf[2] = (slim_char)iself->fEchoChar;
		iTTextBox_WidthEachChars(iself, buf, sizeof(buf), ew);
		if (in_len > 3) {
			return (ew[3] - ew[1] * 2) * (in_len - 2 - 1) + ew[3];
		}
		return ew[in_len];
	}
}
