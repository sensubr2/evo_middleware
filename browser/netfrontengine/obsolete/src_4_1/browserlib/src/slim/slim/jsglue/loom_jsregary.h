/*
	loom_jsregary.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_REGARY_H
#define LOOM_JS_REGARY_H

SLIM_BEGIN_C_LINKAGE

/*
struct TJSRegArray_ {
    slim_opaque fDummy;
};
*/

/* TJSRegArray */
/* slim_int TJSRegArray_Append(TJSRegArray *self, TJSValue *in_value); */ /* be obsolete */
/* void TJSRegArray_GetItem(TJSRegArray *self, slim_int in_i, TJSValue *out_value); */ /* be obsolete */
/* slim_int TJSRegArray_Length(TJSRegArray *self); */ /* be obsolete */
/* TJSValue* TJSRegArray_LocateItem(TJSRegArray *self, slim_int in_i); */ /* be obsolete */
/* TJSValue* TJSRegArray_LockItem(TJSRegArray *self, slim_int in_i); */ /* be obsolete */
/* void TJSRegArray_MakeEmpty(TJSRegArray *self); */ /* be obsolete */
/* slim_int TJSRegArray_Put(TJSThread in_thrd, TJSRegArray *self, TJSValue *in_value); */ /* be obsolete */
/* slim_int TJSRegArray_PutSS(TJSRegArray *self, slim_char *in_s, slim_int in_len); */ /* be obsolete */
/* void TJSRegArray_SetArgc(TJSRegArray *self, slim_int in_argc); */ /* be obsolete */
/* slim_bool TJSRegArray_SetLength(TJSRegArray *self, slim_int in_len); */ /* be obsolete */
/* slim_bool TJSRegArray_ToBoolean(TJSRegArray *self, slim_int in_i); */ /* be obsolete */
/* slim_bool TJSRegArray_ToNumber(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, TJSValue *out_v); */ /* be obsolete */
/* slim_bool TJSRegArray_ToPrimitive(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, slim_int in_hint); */ /* be obsolete */
/* TJSString TJSRegArray_ToString(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i); */ /* be obsolete */
/* TJSString TJSRegArray_ToStringDefaultSS(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, slim_char *in_s, slim_int in_l); */ /* be obsolete */
/* void TJSRegArray_UnlocateItem(TJSRegArray *self, slim_int in_i); */ /* be obsolete */
/* void TJSRegArray_UnlockItem(TJSRegArray *self, slim_int in_i); */ /* be obsolete */
/* slim_int TJSRegArray_BeginVisit(TJSRegArray *self, slim_int in_offset, TJSRegArrayVisit *inout_visit); */ /* be obsolete */
/* void TJSRegArray_EndVisit(TJSRegArray *self, TJSRegArrayVisit *inout_visit); */ /* be obsolete */
/* TJSValue* TJSRegArray_VisitAt(TJSRegArray *self, slim_int in_i, TJSRegArrayVisit *inout_visit); */ /* be obsolete */
/* void TJSRegArray_SetRet(TJSRegArray *self); */ /* be obsolete */
/* void TJSRegArray_SetRefSize(TJSRegArray *self); */ /* be obsolete */

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_REGARY_H */
