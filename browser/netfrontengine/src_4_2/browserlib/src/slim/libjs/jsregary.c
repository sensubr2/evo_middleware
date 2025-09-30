/*
	jsregary.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

SLIM_PRIVATE SLIM_ROM TJSValue cSlim_JSValue_Undefined = {JS_PRM_UNDEFINED};

/* TJSRegArray */

slim_bool
TJSRegArray_GetItemRef(TJSRegArray *self, slim_int in_i, TJSObject *out_obj, TFixedString *out_id)
{
	TJSValue *vp;

	*out_obj = js_obj_nil;
	*out_id = slim_nil;

	SLIM_ASSERT(TJSRegArray_Length(self) >= 3);

	if (in_i < 0 || TJSRegArray_Length(self) < 3)
		return slim_false;

	/* get [obj] */
	vp = TJSRegArray_LocateBuffer(self);
	vp += in_i;
	if (TJSValue_IsObj(vp)) {
		*out_obj = TJSValue_Obj(vp);
	} else if (TJSValue_IsNull(vp)) {
		*out_obj = js_obj_nil;
	} else {
		TJSRegArray_UnlocateBuffer(self);
		return slim_false;
	}
	vp++;
	/* get [ID] */
	if (TJSValue_IsLID(vp)) {
		*out_id = TJSValue_LID(vp);
	} else {
		TJSRegArray_UnlocateBuffer(self);
		return slim_false;
	}
	TJSRegArray_UnlocateBuffer(self);
	return slim_true;
}

slim_bool
TJSRegArray_Initialize(TJSRegArray *self, TJSRegContainerArray in_container, TJSRegArray *in_caller)
{
	self->fArgc = -1;
	self->fRet = -1;
	self->fDVCookie = 0;
	self->fRefSize = 0;
	return TJSCompoArray_Initialize(&(self)->fBase, in_container, &in_caller->fBase);
}

slim_int
TJSRegArray_Put(TJSThread in_thrd, TJSRegArray *self, TJSValue *in_v)
{
	slim_int len;
	TJSValue v;

	TJSValue_Use(in_v, &v);
	len = TJSRegArray_Append(self, &v);
	if (len < 0) {
		TJSValue_Delete(&v);
		TJSThread_SetMemoryError(in_thrd);
	}
	return len;
}

/* duplicate TJSString and append it. */

slim_int
TJSRegArray_PutJS(TJSRegArray *self, TJSString in_ts)
{
	slim_int i;
	TJSString ts;
	TJSValue v;

	ts = JSString_NewJS(in_ts);
	if (!ts)
		return -1;
	TJSValue_SetJS(&v, ts);
	i = TJSRegArray_Append(self, &v);
	if (i < 0) {
		TJSString_Delete(ts);
	}
	return i;
}

slim_int
TJSRegArray_PutSS(TJSRegArray *in_reg, slim_char *in_s, slim_int in_l)
{
	slim_int ix;
	TJSString ts;
	TJSValue v;

	ts = JSString_NewSS(in_s, in_l);
	if (!ts)
		return -1;
	TJSValue_SetJS(&v, ts);
	ix = TJSRegArray_Append(in_reg, &v);
	if (ix == -1)
		TJSString_Delete(ts);
	return ix;
}

TJSValue *
TJSRegArray_LockItem(TJSRegArray *self, slim_int in_i)
{
	if (in_i < TJSRegArray_Length(self))
		return TJSRegArray_LockItemX(self, in_i);
	return (TJSValue*)&cSlim_JSValue_Undefined;
}

void
TJSRegArray_UnlockItem(TJSRegArray *self, slim_int in_i)
{
	if (in_i < TJSRegArray_Length(self))
		TJSRegArray_UnlockItemX(self, in_i);
}

TJSValue *
TJSRegArray_LocateItem(TJSRegArray *self, slim_int in_i)
{
	if (in_i < TJSRegArray_Length(self))
		return TJSRegArray_LocateItemX(self, in_i);
	return (TJSValue*)&cSlim_JSValue_Undefined;
}

void
TJSRegArray_UnlocateItem(TJSRegArray *self, slim_int in_i)
{
	if (in_i < TJSRegArray_Length(self))
		TJSRegArray_UnlocateItemX(self, in_i);
}

void
TJSRegArray_SetItem(TJSRegArray *self, slim_int in_i, TJSValue *in_v)
{
	if (in_i < TJSRegArray_Length(self)) {
		TJSRegArray_SetItemX(self, in_i, in_v);
		return;
	}
	SLIM_ASSERT(slim_false);
}

void
TJSRegArray_GetItem(TJSRegArray *self, slim_int in_i, TJSValue *out_v)
{
	if (in_i < TJSRegArray_Length(self)) {
		TJSRegArray_GetItemX(self, in_i, out_v);
		return;
	}
	TJSValue_SetUndefined(out_v);
}

void
TJSRegArray_TidyLastN(TJSRegArray *self, slim_int in_n)
{
	TJSValue *vp, *top;

	SLIM_ASSERT(in_n <= TJSRegArray_Length(self));
	top = TJSRegArray_LocateTop(self);
	vp = &top[-in_n];
	for(; vp < top; vp++) {
		TJSValue_Delete(vp);
	}
	TJSRegArray_UnlocateTop(self);
	TJSRegArray_RemoveLastN(self, in_n);
}

slim_bool
TJSRegArray_SetLength(TJSRegArray *self, slim_int in_l)
{
	slim_int l;
	TJSValue v;

	l = TJSRegArray_Length(self);
	if (l > in_l) {
		TJSRegArray_TidyLastN(self, l - in_l);
		return slim_true;
	}
	for(; l < in_l; l++) {
		TJSValue_SetUndefined(&v);
		if (TJSRegArray_Append(self, &v) == -1)
			return slim_false;
	}
	return slim_true;
}

slim_bool
TJSRegArray_ConcatArg(TJSThread in_thrd, TJSRegArray *in_dst, TJSRegArray *in_src)
{
	slim_int i, offset, argc;
	TJSValue value;

	argc = TJSRegArray_Argc(in_src);
	offset = TJSRegArray_Length(in_src) - argc;

	for(i = 0; i < argc; i++) {
		TJSRegArray_GetItem(in_src, offset + i, &value);
		if (TJSRegArray_Put(in_thrd, in_dst, &value) == -1)
			return slim_false;
	}
	return slim_true;
}

void
TJSRegArray_TidyArg(TJSRegArray *self)
{
	slim_int n;

	SLIM_ASSERT(TJSRegArray_Argc(self) != -1 && TJSRegArray_RefSize(self) > 0);
	n = TJSRegArray_Argc(self) + TJSRegArray_RefSize(self) - 1;
	TJSRegArray_TidyLastN(self, n);
}

void
TJSRegArray_TidyLast(TJSRegArray *self)
{
	TJSValue *vp;

	SLIM_ASSERT(TJSRegArray_Length(self) > 0);
	vp = TJSRegArray_LocateLast(self);
	TJSValue_Delete(vp);
	TJSRegArray_UnlocateLast(self);
	TJSRegArray_RemoveLast(self);
}

slim_bool
TJSRegArray_TidyLastToBoolean(TJSRegArray *self)
{
	TJSValue *vp;
	slim_bool b;

	SLIM_ASSERT(TJSRegArray_Length(self) > 0);
	vp = TJSRegArray_LocateLast(self);
	b = TJSValue_ToBoolean(vp);
	TJSValue_Delete(vp);
	TJSRegArray_UnlocateLast(self);
	TJSRegArray_RemoveLast(self);
	return b;
}

/* progress functions */

static slim_int
TJSRegArray_ObjToPrimitive(TJSThread in_thrd, TJSObject in_obj, TJSRegArray *in_reg,
						   slim_int in_i, slim_int in_hint)
{
	slim_int cookie, i, retry, err;

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1)) {
			TJSThread_SetMemoryError(in_thrd);
			return SLIM_E_NOMEM;
		}
	}

	cookie = in_reg->fDVCookie;
	i = cookie >> 1;
	retry = cookie & 1;
	if (in_i < i)
		return SLIM_E_INVAL;

	if (cookie < in_i * 2) {
		in_reg->fDVCookie = in_i * 2;
		i = in_i;
		retry = 0;
	}

	in_reg->fArgc = 0;
	in_reg->fRet = in_i;
	in_reg->fRefSize = 1;
	for(; retry < 2; retry++) {
		in_reg->fDVCookie++;
		err = TJSObject_InvokeDefaultValue(in_thrd, in_obj, in_hint, retry);
		switch (err) {
		case SLIM_E_OK:
			/* success to get the return value of obj.toString() or obj.valueOf() */
			return err;
		case SLIM_E_FOUND:
			/* success to call obj.toString() or obj.valueOf() */
			return SLIM_E_GENERIC;
		default:
			SLIM_ASSERT(slim_false);
			/* fall through */
		case SLIM_E_GENERIC:
			in_reg->fDVCookie--;
			return err;
		case SLIM_E_NOTFOUND:
			break;
		}
	}
	TJSThread_SetTypeError(in_thrd);
	return SLIM_E_GENERIC;
}

/*
	return value
		slim_true	-> ToPrimitive was not invoked.
		slim_false	-> ToPrimitive was invoked or an error occured. 
 */

slim_bool
TJSRegArray_ToPrimitive(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i,
						slim_int in_hint)
{
	TJSValue *vp;
	TJSObject obj;

	vp = TJSRegArray_LocateItem(in_reg, in_i);
	if (!TJSValue_IsObj(vp)) {
		TJSRegArray_UnlocateItem(in_reg, in_i);
		return slim_true;
	}
	obj = TJSValue_Obj(vp);
	TJSRegArray_UnlocateItem(in_reg, in_i);

	return TJSRegArray_ObjToPrimitive(in_thrd, obj, in_reg, in_i, in_hint) == SLIM_E_INVAL;
}

TJSString
TJSRegArray_ToString(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i)
{
	TJSString ts;
	TJSValue *vp, v;
	TJSObject obj;
	slim_int err;

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1)) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_nil;
		}
	}

	vp = TJSRegArray_LocateItemX(in_reg, in_i);
	if (TJSValue_IsObj(vp)) {
		obj = TJSValue_Obj(vp);
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		err = TJSRegArray_ObjToPrimitive(in_thrd, obj, in_reg, in_i, JS_HINT_STRING);
		switch(err) {
		case SLIM_E_OK:
			vp = TJSRegArray_LocateItemX(in_reg, in_i);
			if (!TJSValue_IsObj(vp))
				break;
			TJSRegArray_UnlocateItemX(in_reg, in_i);
			SLIM_ASSERT(slim_false);
			/* through */
		case SLIM_E_INVAL:
			TJSThread_SetTypeError(in_thrd);
			return slim_nil;
		default:
			return slim_nil;
		}
	}
	if (TJSValue_IsString(vp)) {
		ts = TJSValue_JS(vp);
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		return ts;
	} else {
		v = *vp;
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		ts = TJSValue_MakeString(&v);
		if (!ts) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_nil;
		}
		vp = TJSRegArray_LocateItemX(in_reg, in_i);
		TJSValue_Delete(vp);
		TJSValue_SetJS(vp, ts);
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		return ts;
	}
}

/*
	  If reg[in_i] doesn't exist, return JSString_NewSS(in_s, in_l);
	Otherwise, return toString(reg[in_i]);
*/

TJSString
TJSRegArray_ToStringDefaultSS(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i,
							  slim_char *in_s, slim_int in_l)
{
	TJSString ts;
	TJSValue v;

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1))
			goto mem_err;
		ts = JSString_NewSS(in_s, in_l);
		if (!ts)
			goto mem_err;
		TJSValue_SetJS(&v, ts);
		/* It isn't need to delete in_reg[in_i] */
		TJSRegArray_SetItemX(in_reg, in_i, &v);
		return ts;
	}
	return TJSRegArray_ToString(in_thrd, in_reg, in_i);

mem_err:
	TJSThread_SetMemoryError(in_thrd);
	return slim_nil;
}

/*
	  If reg[in_i] doesn't exist or reg[in_i] equals undefined, 
	return JSString_NewSS(in_s, in_l);
	  Otherwise, return toString(reg[in_i]);
*/

TJSString
TJSRegArray_ToStringUndefinedSS(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i,
							  slim_char *in_s, slim_int in_l)
{
	TJSString ts;
	TJSValue v;

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1))
			goto mem_err;
	}
	TJSRegArray_GetItemX(in_reg, in_i, &v);
	if (TJSValue_IsUndefined(&v)) {
		ts = JSString_NewSS(in_s, in_l);
		if (!ts)
			goto mem_err;
		TJSValue_SetJS(&v, ts);
		/* It isn't need to delete in_reg[in_i] */
		TJSRegArray_SetItemX(in_reg, in_i, &v);
		return ts;
	}

	return TJSRegArray_ToString(in_thrd, in_reg, in_i);

mem_err:
	TJSThread_SetMemoryError(in_thrd);
	return slim_nil;
}

slim_bool
TJSRegArray_ToNumber(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, TJSValue *out_v)
{
	TJSValue *vp, v;
	TJSObject obj;
	slim_int err;

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1)) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_false;
		}
	}

	vp = TJSRegArray_LocateItemX(in_reg, in_i);
	if (TJSValue_IsObj(vp)) {
		obj = TJSValue_Obj(vp);
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		err = TJSRegArray_ObjToPrimitive(in_thrd, obj, in_reg, in_i, JS_HINT_NUMBER);
		switch(err) {
		case SLIM_E_OK:
			vp = TJSRegArray_LocateItemX(in_reg, in_i);
			if (!TJSValue_IsObj(vp))
				break;
			TJSRegArray_UnlocateItemX(in_reg, in_i);
			SLIM_ASSERT(slim_false);
			/* through */
		case SLIM_E_INVAL:
			TJSThread_SetTypeError(in_thrd);
			return slim_false;
		default:
			return slim_false;
		}
	}
	if (TJSValue_IsNumber(vp)) {
		if (out_v) *out_v = *vp;
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		return slim_true;
	} else {
		if (out_v) {
			TJSValue_ToNumber(vp, TJSThread_Context(in_thrd), out_v);
			TJSValue_Delete(vp);
			*vp = *out_v;
		} else {
			TJSValue_ToNumber(vp, TJSThread_Context(in_thrd), &v);
			TJSValue_Delete(vp);
			*vp = v;
		}
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		return slim_true;
	}
}

slim_bool
TJSRegArray_ToNumberDefault(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i,
							TJSValue *inout_v)
{
	SLIM_ASSERT(TJSValue_IsNumber(inout_v));

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1)) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_false;
		}
		TJSRegArray_SetItemX(in_reg, in_i, inout_v);
		return slim_true;
	}
	return TJSRegArray_ToNumber(in_thrd, in_reg, in_i, inout_v);
}

slim_bool
TJSRegArray_ToNumberUndefined(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i,
							  TJSValue *inout_v)
{
	TJSValue *vp;

	SLIM_ASSERT(TJSValue_IsNumber(inout_v));

	if (TJSRegArray_Length(in_reg) < in_i + 1) {
		if (!TJSRegArray_SetLength(in_reg, in_i + 1)) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_false;
		}
	}

	vp = TJSRegArray_LocateItemX(in_reg, in_i);
	if (TJSValue_IsUndefined(vp)) {
		*vp = *inout_v;
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		return slim_true;
	} else if (TJSValue_IsNumber(vp)) {
		*inout_v = *vp;
		TJSRegArray_UnlocateItemX(in_reg, in_i);
		return slim_true;
	}
	TJSRegArray_UnlocateItemX(in_reg, in_i);

	return TJSRegArray_ToNumber(in_thrd, in_reg, in_i, inout_v);
}

slim_bool
TJSRegArray_ToBoolean(TJSRegArray *in_reg, slim_int in_i)
{
	TJSValue v;
	TJSRegArray_GetItem(in_reg, in_i, &v);
	return TJSValue_ToBoolean(&v);
}

TJSString
TJSRegArray_MakeString(TJSRegArray *in_reg, slim_int in_i)
{
	TJSString ts;

	ts = TJSValue_MakeString(TJSRegArray_LockItem(in_reg, in_i));
	TJSRegArray_UnlockItem(in_reg, in_i);
	return ts;
}

/* arguments[in_s] + sep + ... + sep + arguments[in_e] */

TJSString
TJSRegArray_MakeConcatString(TJSRegArray *in_reg, slim_int in_st, slim_int in_ed,
							 slim_char *in_s, slim_int in_l)
{
	slim_int i, ix, len;
	TJSStringFormatCookie cookie;
	TJSString s;
	TJSRegArrayVisit visit;
	TJSValue *vp;

	s = JSString_NewSS(slim_nil, 0);
	if (!s)
		return slim_nil;
	len = TJSRegArray_BeginVisit(in_reg, 0, &visit);
	if (len > 0) {
		TJSString_StartFormat(s, &cookie);
		for(i = in_st; i <= in_ed; i++) {
			ix = (i >= 0) ? i : len + i;
			vp = TJSRegArray_VisitAt(in_reg, ix, &visit);
			if (!TJSString_FormatTJSValue(s, &cookie, vp))
				goto mem_err;
			if (i < in_ed && in_l > 0)
				if (!TJSString_FormatSS(s, &cookie, in_s, in_l))
					goto mem_err;
		}
		TJSString_EndFormat(s, &cookie);
		TJSRegArray_EndVisit(in_reg, &visit);
	}
	return s;

mem_err:
	TJSString_EndFormat(s, &cookie);
	TJSRegArray_EndVisit(in_reg, &visit);
	TJSString_Delete(s);
	return slim_nil;
}

void
TJSRegArray_SetResult(TJSThread in_thrd, TJSRegArray *self, TJSValue *in_v)
{
	TJSValue *vp;

	SLIM_ASSERT(self->fRet >= 0 && self->fRet < TJSRegArray_Length(self));
	vp = TJSRegArray_LocateItemX(self, self->fRet);
	TJSValue_Delete(vp);
	*vp = *in_v;
	TJSRegArray_UnlocateItemX(self, self->fRet);
}
#endif /* end !SLIM_CONFIG_LOOM */
