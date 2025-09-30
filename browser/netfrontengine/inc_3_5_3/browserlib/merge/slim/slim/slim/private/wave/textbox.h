/*
	textbox.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_TEXTBOX_H_PRIVATE
#define SLIM_TEXTBOX_H_PRIVATE

SLIM_BEGIN_C_LINKAGE
/*         */
/* TextBox */
/*         */

extern SLIM_ROM TTextBoxClass cSlim_TextBox_Class_Area;
extern SLIM_ROM TTextBoxClass cSlim_TextBox_Class_Field;

/* enumrate */

/* API */

TTextBox TextBox_New(TTextBoxClass *in_class, TTextBoxCBT *in_cbt);
void TTextBox_Delete(TTextBox self);
void TTextBox_GetBaseClass(slim_int in_type, TTextBoxClass *out_class);

#define TTextBox_Lock(self) ((iTTextBox *)slim_handle_lock((slim_handle)(self)))
#define TTextBox_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TTextBox_Locate(self) ((iTTextBox *)slim_handle_locate((slim_handle)(self)))
#define TTextBox_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))


#define iTTextBox_Type(iself) ((iself)->fClass->fType)
slim_int TTextBox_Type(TTextBox self);

void TTextBox_SetCBT(TTextBox self, TTextBoxCBT *in_cbt);
#define iTTextBox_SetCBT(iself, in_cbt) ((iself)->fCBT = (in_cbt))
void TTextBox_GetCBT(TTextBox self, TTextBoxCBT *out_cbt);
#define iTTextBox_GetCBT(iself, out_cbt) ((out_cbt) = (iself)->fCBT)

slim_bool TTextBox_SetCharSet(TTextBox self, slim_int in_charset);
#define iTTextBox_SetCharSet(iself, in_charset)  ((iself)->fCharSet = (in_charset))
slim_int TTextBox_CharSet(TTextBox self);
#define iTTextBox_CharSet(iself) ((iself)->fCharSet)

#define iTTextBox_Wnd(iself) ((iself)->fWnd)
#define iTTextBox_SetWnd(iself,in_wnd) ((iself)->fWnd = (in_wnd))

void TTextBox_SetCS(TTextBox self, slim_char *in_s);
void TTextBox_SetTS(TTextBox self, TString in_s);
void TTextBox_SetFS(TTextBox self, TFixedString in_s);

slim_bool TTextBox_InsertCS(TTextBox self, slim_int in_pos, slim_char *in_s);
slim_bool TTextBox_InsertTS(TTextBox self, slim_int in_pos, TString in_s);
slim_bool TTextBox_InsertFS(TTextBox self, slim_int in_pos, TFixedString in_s);

/* API (virtual) */
#define BASE(iself) ((iTTextBox *)iself)
#define INVOKE(iself,m)	((*(BASE(iself))->fClass->fVFT.m) (BASE(iself)))
#define INVOKE1(iself,m,x1)	((*(BASE(iself))->fClass->fVFT.m) (BASE(iself), x1))
#define INVOKE2(iself,m,x1,x2) ((*(BASE(iself))->fClass->fVFT.m) (BASE(iself), x1,x2))
#define INVOKE3(iself,m,x1,x2,x3) ((*(BASE(iself))->fClass->fVFT.m) (BASE(iself), x1,x2,x3))

void TTextBox_SetSS(TTextBox self, slim_char *in_s, slim_int in_len);
#define iTTextBox_SetSS(iself, in_s, in_len) INVOKE2(iself, fSetSS, in_s, in_len)
void iTTextBoxSuper_SetSS(iTTextBox *iself, slim_char *in_s, slim_int in_len);

slim_bool TTextBox_InsertSS(TTextBox self, slim_int in_pos, slim_char *in_str, slim_int in_len);
#define iTTextBox_InsertSS(iself, in_pos, in_str, in_len) INVOKE3(iself, fInsertSS, in_pos, in_str, in_len)
slim_int iTTextBoxSuper_InsertSS(iTTextBox *iself, slim_int in_pos, slim_char *in_str, slim_int in_len);

slim_bool TTextBox_InsertAS(TTextBox self, slim_int in_pos, TAttributedString *in_as);
#define iTTextBox_InsertAS(iself, in_pos, in_str) INVOKE2(iself, fInsertAS, in_pos, in_as)
slim_int iTTextBoxSuper_InsertAS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as);
slim_int iTTextBoxSuper_InsertASS(iTTextBox *iself, slim_int in_pos, TAttributedString *in_as, slim_int in_len);

void TTextBox_DeleteChars(TTextBox self, slim_int in_pos, slim_int in_len);
#define iTTextBox_DeleteChars(iself, in_pos, in_len) INVOKE2(iself, fDeleteChars, in_pos, in_len)
void iTTextBoxSuper_DeleteChars(iTTextBox *iself, slim_int in_pos, slim_int in_len);

void TTextBox_SetWH(TTextBox self, slim_int in_width, slim_int in_height);
#define iTTextBox_SetWH(iself, in_width, in_height) INVOKE2(iself, fSetWH, in_width, in_height)
void iTTextBoxSuper_SetWH(iTTextBox *iself, slim_int in_width, slim_int in_height);

void TTextBox_Resize(TTextBox self, slim_int in_width, slim_int in_height);
#define iTTextBox_Resize(iself, in_width, in_height) INVOKE2(iself, fResize, in_width, in_height)
void iTTextBoxSuper_Resize(iTTextBox *self, slim_int in_width, slim_int in_height);

void TTextBox_Show(TTextBox self);
#define iTTextBox_Show(iself) INVOKE(iself, fShow)
void iTTextBoxSuper_Show(iTTextBox *self);

void TTextBox_Hide(TTextBox self);
#define iTTextBox_Hide(iself) INVOKE(iself, fHide)
void iTTextBoxSuper_Hide(iTTextBox *self);

slim_bool TTextBox_CaretPos(TTextBox self);
#define iTTextBox_CaretPos(iself) INVOKE(iself, fCaretPos)
slim_int iTTextBoxSuper_CaretPos(iTTextBox *iself);

slim_bool TTextBox_XY2Pos(TTextBox self, slim_int in_x, slim_int in_y);
#define iTTextBox_XY2Pos(iself, in_x, in_y) INVOKE2(iself, fXY2Pos, in_x, in_y)
slim_bool iTTextBoxSuper_XY2Pos(iTTextBox *iself, slim_int in_x, slim_int in_y);

slim_bool TTextBox_SetCaretPos(TTextBox self, slim_int in_pos);
#define iTTextBox_SetCaretPos(iself, in_pos) INVOKE1(iself, fSetCaretPos, in_pos)
slim_bool iTTextBoxSuper_SetCaretPos(iTTextBox *self, slim_int in_pos);

slim_bool TTextBox_MoveCaret(TTextBox self, slim_int in_dir);
#define iTTextBox_MoveCaret(iself, in_dir) INVOKE1(iself, fMoveCaret, in_dir)
slim_bool iTTextBoxSuper_MoveCaret(iTTextBox *self, slim_int in_dir);

slim_int TTextBox_SeekCaretPos(TTextBox self, slim_int in_dir);
#define iTTextBox_SeekCaretPos(iself, in_dir) INVOKE1(iself, fSeekCaretPos, in_dir)
slim_int iTTextBoxSuper_SeekCaretPos(iTTextBox *self, slim_int in_dir);

#define TTextBox_InvalCaretRect(self) TTextBox_MoveCaret(self, 0)
#define iTTextBox_InvalCaretRect(iself) iTTextBox_MoveCaret(iself, 0)

slim_bool TTextBox_DoScroll(TTextBox self, slim_int in_dx, slim_int in_dy);
#define iTTextBox_DoScroll(iself, in_dx, in_dy) INVOKE2(iself, fDoScroll, in_dx, in_dy)
slim_bool iTTextBoxSuper_DoScroll(iTTextBox *self, slim_int in_dx, slim_int in_dy);

slim_bool TTextBox_SetScrollPos(TTextBox self, slim_int in_x, slim_int in_y);
#define iTTextBox_SetScrollPos(iself, in_x, in_y) INVOKE2(iself, fSetScrollPos, in_x, in_y)
slim_bool iTTextBoxSuper_SetScrollPos(iTTextBox *self, slim_int in_x, slim_int in_y);

slim_int TTextBox_PageSize(TTextBox self);
#define iTTextBox_PageSize(iself) INVOKE(iself, fPageSize)

/* Event Handler */

slim_bool TTextBox_EvPaint(TTextBox self, struct TEvent_ *in_ev, slim_opaque in_g);
#define iTTextBox_EvPaint(iself, in_event, in_g) INVOKE2(iself, fEvPaint, in_event, in_g)
slim_bool iTTextBoxSuper_EvPaint(iTTextBox *self, struct TEvent_ *in_event, slim_opaque in_g);

slim_bool TTextBox_EvKeyDown(TTextBox self, struct TEvent_ *in_ev);
#define iTTextBox_EvKeyDown(iself, in_event) INVOKE1(iself, fEvKeyDown, in_event)
slim_bool iTTextBoxSuper_EvKeyDown(iTTextBox *self, struct TEvent_ *in_event);

/* internal API (virtual) */

#define iTTextBox_NextCaretPos(iself, in_str, in_len, in_pos) INVOKE3(iself, fNextCaretPos, in_str, in_len, in_pos)
slim_int iTTextBoxSuper_NextCaretPos(iTTextBox *self, slim_char *in_str, slim_int in_len, slim_int in_pos);

#define iTTextBox_NextLFPos(iself, in_str, in_len, in_pos) INVOKE3(iself, fNextLFPos, in_str, in_len, in_pos)
slim_int iTTextBoxSuper_NextLFPos(iTTextBox *self, slim_char *in_str, slim_int in_len, slim_int in_pos);

/* internal API (Super) */

void iTTextBoxSuper_InvalAll(iTTextBox *iself);
#define iTTextBox_InvalAll(iself) iTTextBoxSuper_InvalAll(BASE(iself))

void iTTextBoxSuper_IgnoreEnter(iTTextBox *iself, slim_bool in_flag);
#define iTTextBox_IgnoreEnter(iself, flag) iTTextBoxSuper_IgnoreEnter(BASE(iself), flag)

slim_bool iTTextBoxSuper_IsIgnoreEnter(iTTextBox *iself);
#define iTTextBox_IsIgnoreEnter(iself) iTTextBoxSuper_IsIgnoreEnter(BASE(iself))

void iTTextBoxSuper_AutoCropString(iTTextBox *iself, slim_bool in_flag);
#define iTTextBox_AutoCropString(iself, flag) iTTextBoxSuper_AutoCropString(BASE(iself), flag)

slim_bool iTTextBoxSuper_IsAutoCropString(iTTextBox *iself);
#define iTTextBox_IsAutoCropString(iself) iTTextBoxSuper_IsAutoCropString(BASE(iself))

slim_int * iTTextBoxSuper_NewWidthEachChars(iTTextBox *iself, slim_char *in_s, slim_int in_len, slim_int *out_maxlen);
#define iTTextBox_NewWidthEachChars(iself, in_s, in_len, out_maxlen) iTTextBoxSuper_NewWidthEachChars(BASE(iself), in_s, in_len, out_maxlen)

#define iTTextBoxSuper_DeleteWidthEachChars(iself, array) slim_memory_free(array)
#define iTTextBox_DeleteWidthEachChars(iself, array) iTTextBoxSuper_DeleteWidthEachChars(BASE(iself), array)

slim_int iTTextBoxSuper_PrevCaretPos(iTTextBox *iself, slim_char *in_s, slim_int in_len, slim_int in_pos);
#define iTTextBox_PrevCaretPos(iself, in_s, in_len, in_pos) iTTextBoxSuper_PrevCaretPos(BASE(iself), in_s, in_len, in_pos)

slim_bool iTTextBoxSuper_IsFirstByte(iTTextBox *self, slim_char *in_str, slim_int in_len, slim_int in_pos);
#define iTTextBox_IsFirstByte(iself, in_str, in_len, in_pos) iTTextBoxSuper_IsFirstByte(BASE(iself), in_str, in_len, in_pos)

void iTTextBoxSuper_DrawCaret(iTTextBox *iself, slim_opaque in_g, slim_int in_start, slim_int in_off, slim_int in_y);
#define iTTextBox_DrawCaret(iself, in_g, in_start, in_off, in_y) iTTextBoxSuper_DrawCaret(BASE(iself), in_g, in_start, in_off, in_y)

slim_bool iTTextBoxSuper_EvKeyDown_DEL(iTTextBox *iself);
#define iTTextBox_EvKeyDown_DEL(iself) iTTextBoxSuper_EvKeyDown_DEL(BASE(iself))

slim_bool iTTextBoxSuper_EvKeyDown_BS(iTTextBox *iself);
#define iTTextBox_EvKeyDown_BS(iself) iTTextBoxSuper_EvKeyDown_BS(BASE(iself))

/* API (super) */

TString TTextBox_TString(TTextBox self);
#define iTTextBox_TString(iself) iTTextBoxSuper_TString(BASE(iself))
TString iTTextBoxSuper_TString(iTTextBox *iself);

slim_int TTextBox_Length(TTextBox self);
#define iTTextBox_Length(iself) iTTextBoxSuper_Length(BASE(iself))
slim_int iTTextBoxSuper_Length(iTTextBox *iself);

void TTextBox_SetEchoChar(TTextBox self, slim_int in_echochar);
#define iTTextBox_SetEchoChar(iself,in_char) iTTextBoxSuper_SetEchoChar(BASE(iself), (in_char))
void iTTextBoxSuper_SetEchoChar(iTTextBox *iself, slim_int in_echochar);

slim_int TTextBox_EchoChar(TTextBox self);
#define iTTextBox_EchoChar(iself) iTTextBoxSuper_EchoChar(BASE(iself))
slim_int iTTextBoxSuper_EchoChar(iTTextBox *iself);

void TTextBox_SetAttribute(TTextBox self, TTextBoxAttr in_attr);
#define iTTextBox_SetAttribute	iTTextBoxSuper_SetAttribute
void iTTextBoxSuper_SetAttribute(iTTextBox *iself, TTextBoxAttr in_attr);

void TTextBox_SetTextAttribute(TTextBox self, slim_int in_start, slim_int in_lengh, TTextBoxAttr in_attr, TTextBoxAttr in_mask);
#define iTTextBox_SetTextAttribute	iTTextBoxSuper_SetTextAttribute
void iTTextBoxSuper_SetTextAttribute(iTTextBox *iself, slim_int in_start, slim_int in_length, TTextBoxAttr in_attr, TTextBoxAttr in_mask);

TTextBoxAttr TTextBox_Attribute(TTextBox self);
#define iTTextBox_Attribute	iTTextBoxSuper_Attribute
TTextBoxAttr iTTextBoxSuper_Attribute(iTTextBox *iself);

TTextBoxAttr TTextBox_TextAttribute(TTextBox self, slim_int in_pos, slim_int *out_start, slim_int *out_len);
#define iTTextBox_TextAttribute	iTTextBoxSuper_TextAttribute
TTextBoxAttr iTTextBoxSuper_TextAttribute(iTTextBox *iself, slim_int in_pos, slim_int *out_start, slim_int *out_len);

#define iTTextBox_UpdateAttribute iTTextBoxSuper_UpdateAttribute
void iTTextBoxSuper_UpdateAttribute(iTTextBox *iself);

slim_bool TTextBox_IsShowing(TTextBox self);
#define iTTextBox_IsShowing(iself) iTTextBoxSuper_IsShowing(BASE(iself))
slim_bool iTTextBoxSuper_IsShowing(iTTextBox *iself);

slim_bool TTextBox_SendEvent(TTextBox self, struct TEvent_ *in_event);
#define iTTextBox_SendEvent(iself, in_ev) iTTextBoxSuper_SendEvent(BASE(iself), in_ev) /* fake -> CbSendEvent */

void TTextBox_SetFontMetrics(TTextBox self, TFontMetrics *in_met);
#define iTTextBox_SetFontMetrics(iself, in_met) iTTextBoxSuper_SetFontMetrics(BASE(iself), in_met)
void iTTextBoxSuper_SetFontMetrics(iTTextBox *iself, TFontMetrics *in_met);
 
void TTextBox_SetLimitLength(TTextBox self, slim_int in_limit);
#define iTTextBox_SetLimtLength(iself, in_limit) iTTextBoxSuper_SetLimetLength(BASE(iself),in_limit)
#define iTTextBoxSuper_SetLimitLength(iself, in_limit) ((iself)->fLimitLength = in_limit)

slim_int TTextBox_LimitLength(TTextBox self);
#define iTTextBox_LimtLength(iself,in_limit) iTTextBoxSuper_LimetLength(BASE(iself))
#define iTTextBoxSuper_LimitLength(iself) ((iself)->fLimitLength)

slim_int iTTextBoxSuper_WidthEachChars(iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int *out_array);
#define iTTextBox_WidthEachChars(iself, in_str, in_len, out_array) iTTextBox_WidthEachChars(iself, in_str, in_len, out_array)

slim_int iTTextBoxSuper_DrawSS(iTTextBox *iself, slim_opaque in_g, slim_int in_x, slim_int in_y, slim_char *in_s, slim_int in_len, slim_int in_offset, TTextBoxAttr in_attr);
#define iTTextBox_DrawSS(iself, in_g, in_x, in_y, in_s, in_len, in_offset, in_attr) iTTextBoxSuper_DrawSS(iself, in_g, in_x, in_y, in_s, in_len, in_offset, in_attr)

slim_int iTTextBoxSuper_WidthSS(iTTextBox *iself, slim_char *in_s, slim_int in_len);
#define iTTextBox_WidthSS(iself, in_s, in_len) iTTextBoxSuper_WidthSS(iself, in_s, in_len)

void TTextBox_ReadOnly(TTextBox self, slim_bool in_flag);
void iTTextBoxSuper_ReadOnly(iTTextBox *iself, slim_bool in_flag);
#define iTTextBox_ReadOnly(iself, flag) iTTextBoxSuper_ReadOnly(BASE(iself), in_flag)

slim_bool TTextBox_IsReadOnly(TTextBox self);
slim_bool iTTextBoxSuper_IsReadOnly(iTTextBox *iself);
#define iTTextBox_IsReadOnly(iself) iTTextBoxSuper_IsReadOnly(BASE(iself))

slim_bool TTextBox_SetSelectedRange(TTextBox self, slim_int in_pos, slim_int in_len, slim_int in_caret_dir);
#define iTTextBox_SetSelectedRange(iself, in_pos, in_len, in_caret_dir) iTTextBoxSuper_SetSelectedRange(iself, in_pos, in_len, in_caret_dir)
slim_bool iTTextBoxSuper_SetSelectedRange(iTTextBox *iself, slim_int in_pos, slim_int in_len, slim_int in_caret_dir);

slim_bool TTextBox_SelectedRange(TTextBox self, slim_int *out_pos, slim_int *out_len, slim_int *out_caret_dir);
#define iTTextBox_SelectedRange(iself, out_pos, out_len, out_caret_dir) iTTextBoxSuper_SelectedRange(iself, out_pos, out_len, out_caret_dir)
slim_bool iTTextBoxSuper_SelectedRange(iTTextBox *iself, slim_int *out_pos, slim_int *out_len, slim_int *out_caret_dir);

slim_bool TTextBox_ReplaceSS(TTextBox self, slim_int in_pos, slim_int in_len, slim_char *in_str, slim_int in_strlen);
#define iTTextBox_ReplaceSS(iself, in_pos, in_len, in_str, in_strlen) iTTextBoxSuper_ReplaceSS(iself, in_pos, in_len, in_str, in_strlen)
slim_bool iTTextBoxSuper_ReplaceSS(iTTextBox *iself, slim_int in_pos, slim_int in_len, slim_char *in_str, slim_int in_strlen);

/* API (Area) */

#define TTextBoxArea_Lock(self) ((iTTextBoxArea *)TTextBox_Lock(self))
#define TTextBoxArea_Unlock(self) TTextBox_Unlock(self)
#define TTextBoxArea_Locate(self) ((iTTextBoxArea *)TTextBox_Locate(self))
#define TTextBoxArea_Unlocate(self) TTextBox_Unlocate(self)

#define TextBoxArea_New(in_cbt) ((TTextBoxArea)(TextBox_New((TTextBoxClass *)&cSlim_TextBox_Class_Area, in_cbt)))

void iTTextBoxArea_SetLineSkip(iTTextBoxArea *iself, slim_int in_height);

void TTextBoxArea_SetLimitLines(TTextBoxArea self, slim_int in_limit);
#define iTTextBoxArea_SetLimitLines(iself, in_limit) ((iself)->fLimitLines = in_limit)

slim_int TTextBoxArea_LimitLines(TTextBoxArea self);
#define iTTextBoxArea_LimitLines(iself) ((iself)->fLimitLines)

slim_int iTTextBoxArea_NumOfLine(iTTextBoxArea *iself);

/* API (Field) */

#define TTextBoxField_Lock(self) ((iTTextBoxField *)TTextBox_Lock(self))
#define TTextBoxField_Unlock(self) TTextBox_Unlock(self)
#define TTextBoxField_Locate(self) ((iTTextBoxField *)TTextBox_Locate(self))
#define TTextBoxField_Unlocate(self) TTextBox_Unlocate(self)

#define TextBoxField_New(in_cbt) ((TTextBoxField)(TextBox_New((TTextBoxClass *)&cSlim_TextBox_Class_Field, in_cbt)))

void iTTextBoxField_SetMinHStep(iTTextBoxField *iself, slim_int in_step);

/* Call Back */
#define CBF(proc) (*(BASE(iself))->fCBT->proc)
#define CB(proc,args) (CBF(proc) args)

#define iTTextBox_CbSendEvent(iself, in_event) (CB(fSendEvent,(BASE(iself), in_event)))
#define iTTextBox_CbNotify(iself, in_status, in_arg) (CB(fNotify,(BASE(iself), in_status, in_arg)))

#define iTTextBox_CbDrawSS(iself, in_g, in_x, in_y, in_s, in_len, in_attr, in_selected) (CB(fDrawSS,(BASE(iself), in_g, in_x, in_y, in_s, in_len, in_attr, in_selected)))
#define iTTextBox_CbGetFontMetrics(iself, out_met) (CB(fGetFontMetrics,(BASE(iself), out_met)))
#define iTTextBox_CbWidthEachChars(iself, in_s, in_len, out_array) (CB(fWidthEachChars,(BASE(iself), in_s, in_len, out_array)))
#define iTTextBox_CbCaretRect(iself, in_rect, in_s, out_rect) (CB(fCaretRect,(BASE(iself), in_rect, in_s, out_rect)))
#define iTTextBox_CbDrawCaret(iself, in_g, in_rect, in_s) (CB(fDrawCaret,(BASE(iself), in_g, in_rect, in_s)))
#define iTTextBox_CbFillBG(iself, in_g, in_rect, in_is_caret_line) (CB(fFillBG,(BASE(iself), in_g, in_rect, in_is_caret_line)))
#define iTTextBox_CbInvalRect(iself, in_rect) (CB(fInvalRect,(BASE(iself), in_rect)))
#define iTTextBox_CbVisibleRect(iself, in_g, out_rect) (CB(fVisibleRect,(BASE(iself), in_g, out_rect)))
#define iTTextBox_CbSetVScrollbar(iself, in_length, in_pos, in_size) (CB(fSetVScrollbar,(BASE(iself), in_length, in_pos, in_size)))

#define iTTextBox_CbWidthSS(iself, in_s, in_len) iTTextBox_CbWidthEachChars(BASE(iself), in_s, in_len, slim_nil)

/* TSM */

enum {
	SLIM_TSM_MODE_DISABLE = 0,
	SLIM_TSM_MODE_OFF,
	SLIM_TSM_MODE_ON
};

slim_bool TextBoxTSM_Initialize(TTextBoxTSM_CBT *in_cbt);
void TextBoxTSM_Finalize(void);

/* Hook (API for TextBox) */

slim_int TextBoxTSM_Mode(void);
void TextBoxTSM_Disable(void);
void TextBoxTSM_Enable(void);

/* API (for TSM concrete class) */

void TextBoxTSM_Update(TAttributedString *in_as, slim_int in_cpos);
void TextBoxTSM_FixString(TAttributedString *in_as);

SLIM_END_C_LINKAGE

#endif
