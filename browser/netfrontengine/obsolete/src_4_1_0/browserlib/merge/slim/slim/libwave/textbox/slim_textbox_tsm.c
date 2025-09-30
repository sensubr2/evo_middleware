/*
	slim_textbox_field.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwave.h>

slim_int  Slim_TSM_Mode = SLIM_TSM_MODE_DISABLE;
TTextBoxTSM_CBT *Slim_TSM_CBT = slim_nil;

TTextBox  Slim_TSM_Target;
slim_int  Slim_TSM_InitialPos;
slim_int   Slim_TSM_StrLen;
slim_int   Slim_TSM_CaretPos;


slim_bool
TextBoxTSM_Initialize(TTextBoxTSM_CBT *in_cbt)
{
	if(in_cbt == slim_nil){
		return slim_false;
	}

	Slim_TSM_CBT  = in_cbt;
	Slim_TSM_Mode = SLIM_TSM_MODE_OFF;

	return slim_true;
}

void
TextBoxTSM_Finalize()
{
}

/* Hook */

slim_bool
TextBoxTSM_CbOn(TTextBox in_tbox)
{
	if(Slim_TSM_Mode != SLIM_TSM_MODE_OFF){
		return slim_false;
	}
	Slim_TSM_Target = in_tbox;
	Slim_TSM_InitialPos = TTextBox_CaretPos(in_tbox);
	Slim_TSM_StrLen = 0;
	Slim_TSM_CaretPos = 0;
	if(Slim_TSM_CBT->fOn != slim_nil){
		if((* Slim_TSM_CBT->fOn)(in_tbox)){
			Slim_TSM_Mode = SLIM_TSM_MODE_ON;
			return slim_true;
		}
	}
	return slim_false;
}

slim_bool
TextBoxTSM_CbOff()
{
	if(Slim_TSM_Mode != SLIM_TSM_MODE_ON){
		return slim_false;
	}
	if(Slim_TSM_CBT->fOff != slim_nil){
		return (* Slim_TSM_CBT->fOff)();
	}
	return slim_true;
}

slim_bool
TextBoxTSM_CbKeyDown(struct TEvent_ *in_ev)
{
	if(Slim_TSM_CBT->fKeyDown != slim_nil){
		return (* Slim_TSM_CBT->fKeyDown)(in_ev);
	}
	return slim_false;
}

slim_bool
TextBoxTSM_CbMouseDown(struct TEvent_ *in_ev)
{
	if(Slim_TSM_CBT->fMouseDown != slim_nil){
		return (* Slim_TSM_CBT->fMouseDown)(in_ev);
	}
	return slim_false;
}

/* API */

slim_int
TextBoxTSM_Mode()
{
	return Slim_TSM_Mode;
}

void
TextBoxTSM_Off()
{
	iTTextBox *itbox;

	if(Slim_TSM_Mode != SLIM_TSM_MODE_ON){
		return;
	}
	itbox = TTextBox_Lock(Slim_TSM_Target);
	if(Slim_TSM_StrLen != 0){
		iTTextBox_SetCaretPos(itbox, Slim_TSM_InitialPos);
		iTTextBox_DeleteChars(itbox, Slim_TSM_InitialPos, Slim_TSM_StrLen);
	}
	Slim_TSM_Mode = SLIM_TSM_MODE_OFF;
	TTextBox_Unlock(Slim_TSM_Target);
}

void
TextBoxTSM_Disable()
{
	if(Slim_TSM_Mode == SLIM_TSM_MODE_ON){
		TextBoxTSM_Off(); /* XXX result ? */
	}
	Slim_TSM_Mode = SLIM_TSM_MODE_DISABLE;
}

void
TextBoxTSM_Enable()
{
	if(Slim_TSM_CBT != slim_nil){
		Slim_TSM_Mode = SLIM_TSM_MODE_OFF;
	}
}

void
TextBoxTSM_Update(TAttributedString *in_as, slim_int in_cpos)
{
	iTTextBox *itbox;
	SLIM_ASSERT(TAttributedString_Length(in_as) >= in_cpos);

	itbox = TTextBox_Lock(Slim_TSM_Target);
	if(Slim_TSM_StrLen != 0){
		iTTextBox_SetCaretPos(itbox, Slim_TSM_InitialPos);
		iTTextBox_DeleteChars(itbox, Slim_TSM_InitialPos, Slim_TSM_StrLen);
	}

	if(in_as != slim_nil && TAttributedString_Length(in_as) != 0){
		iTTextBox_InsertAS(itbox, Slim_TSM_InitialPos, in_as);
		iTTextBox_SetCaretPos(itbox, Slim_TSM_InitialPos + in_cpos);
		Slim_TSM_CaretPos = in_cpos;
		Slim_TSM_StrLen = TAttributedString_Length(in_as);
	}
	else {
		Slim_TSM_CaretPos = 0;
		Slim_TSM_StrLen = 0;
	}	

	TTextBox_Unlock(Slim_TSM_Target);
}

void
TextBoxTSM_FixString(TAttributedString *in_as)
{
	iTTextBox *itbox;
	slim_int  len;

	itbox = TTextBox_Lock(Slim_TSM_Target);
	if(Slim_TSM_StrLen != 0){
		iTTextBox_SetCaretPos(itbox, Slim_TSM_InitialPos);
		iTTextBox_DeleteChars(itbox, Slim_TSM_InitialPos, Slim_TSM_StrLen);
	}

	if(in_as != slim_nil && ((len = TAttributedString_Length(in_as)) > 0)){
		iTTextBox_InsertAS(itbox, Slim_TSM_InitialPos, in_as);

		Slim_TSM_InitialPos += len;
		Slim_TSM_CaretPos = 0;
		Slim_TSM_StrLen = 0;
		iTTextBox_SetCaretPos(itbox, Slim_TSM_InitialPos);
	}
	else {
		Slim_TSM_CaretPos = 0;
		Slim_TSM_StrLen = 0;
	}	

	TTextBox_Unlock(Slim_TSM_Target);
}
