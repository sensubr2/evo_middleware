/*
	jsarray.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM
/*
	Check whether the given FS indicates a valid index. 
	if self is not an array index, return JS_ARRAY_INDEX_NIL;

	'1234'	=>	return 1234;
	'-1234'	=>	return	JS_ARRAY_INDEX_NIL;
	'1234.5'=>	return	JS_ARRAY_INDEX_NIL;
	'abc'	=>	return	JS_ARRAY_INDEX_NIL;
	NOTE:
	'4294967294' => return 4294967294;
	'4294967295' => return JS_ARRAY_INDEX_NIL;
	(4294967295 is not a valid array index.)
 */

slim_word
js_fs_to_index(TFixedString self, TJSContext in_cnt)
{
	slim_char *s, buf[10];
	slim_int len, len2;
	slim_word i;
	slim_bool b;

	SLIM_WORD_UNINITIALIZE(i);

	SLIM_ASSERT(self != slim_nil);

	s = TFixedString_Lock(self);
	len = TFixedString_Length(self);
	b = len <= 10;
	if (b) {	/* the longest is "4294967295" */
		i = slim_ss_strtoui32(s, len, slim_nil, &len2, 10);
		b = len2 == 0;
		if (b) {
			len2 = slim_format_uint(buf, i);
			b = slim_ss_streq_ss(s, len, buf, len2);
		}
	}
	TFixedString_Unlock(self);
	if (b) {
		if (i >= JS_INT_MAX && !TJSContext_CheckUseDouble(in_cnt))
			b = slim_false;
	}
	return b ? i : JS_ARRAY_INDEX_NIL;
}

slim_bool
TJSObject_InvokePutLength(TJSThread in_thrd, TJSObject self, slim_word in_l)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSValue v;

	TJSValue_SetLength(&v, in_l, TJSThread_Context(in_thrd));
	return TJSObject_InvokePut(in_thrd, self, classe->fFS_length, &v);
}

/* generic */

slim_word
TJSArrayObject_GetLength(TJSThread in_thrd, TJSObject self)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSValue v;

	TJSObject_InvokeGet(in_thrd, self, classe->fFS_length, JS_OBJECTGET_FLAG_NONE, &v);
	if (TJSValue_DeleteNTS(&v))
		return 0;
	return TJSValue_ToUint32(&v, TJSThread_Context(in_thrd));
}

/*
	none generic
	slim_true	->	success.
	slim_false	->	failure.	(memory error or range error)
*/

static slim_bool
TJSArrayObject_PutLength(TJSThread in_thrd, TJSObject self, TJSValue *in_v, slim_int in_attr)
{
	slim_word n_len, o_len, i;
	TListVisit visit;
	TJSBindList *blist;
	iTJSBind *ibind;
	TJSClass *classe;
	TJSContext cnt;
	cnt = TJSThread_Context(in_thrd);
	classe = TJSThread_JSClass(in_thrd);

	if (!TJSValue_ToLength(in_v, cnt, &n_len)) {
		TJSThread_SetRangeError_Length(in_thrd);
		return slim_false;
	}
	o_len = TJSArrayObject_GetLength(in_thrd, self);
	if (n_len < o_len) {
		TJSBindCache_CleanObject(classe, self);
		blist = &TJSObject_Locate(classe, self)->fBindList;
		if (TJSBindList_BeginVisit(blist, slim_pix_nil, &visit)) {
			ibind = TJSBindList_VisitFirst(blist, &visit);
			while(ibind) {
				if (!iTJSBind_IsDeleted(ibind)) {
					i = js_fs_to_index(ibind->fID, cnt);
					if (n_len <= i && i < o_len)
						iTJSBind_Delete(ibind);
				}
				ibind = TJSBindList_VisitNext(blist, &visit);
			}
			TJSBindList_EndVisit(blist, &visit);
		}
		TJSObject_Unlocate(classe, self);
	}
	return TJSObject_Put(in_thrd, self, classe->fFS_length, in_v, JS_A_DONTENUM | JS_A_DONTDELETE);
}

slim_char *
TJSArrayObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Array;
}

/*
	none generic
	slim_true	->	success.
	slim_false	->	failure.	(memory error or range error)
 */

slim_bool
TJSArrayObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop,
				   TJSValue *in_v, slim_int in_attr)
{
	slim_word i;
	TJSValue v;
	TJSContext cnt = TJSThread_Context(in_thrd);
	TJSClass *classe = TJSContext_JSClass(cnt);

	if (TFixedString_EqualFS(in_prop, classe->fFS_length)) {
		return TJSArrayObject_PutLength(in_thrd, in_obj, in_v, in_attr);
	}
	if (!TJSObject_Put(in_thrd, in_obj, in_prop, in_v, in_attr))
		return slim_false;
	i = js_fs_to_index(in_prop, cnt);
	if (i == JS_ARRAY_INDEX_NIL)
		return slim_true;
	if (i < TJSArrayObject_GetLength(in_thrd, in_obj))
		return slim_true;
	TJSValue_SetLength(&v, i + 1, cnt);
	return TJSObject_Put(in_thrd, in_obj, classe->fFS_length, &v, JS_A_DONTENUM | JS_A_DONTDELETE);
}

slim_bool
JSArrayConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return TJSObject_Class(in_class, in_obj) == in_class->fJSArrayObjectClass;
}

TJSObject
JSArrayConstructor_GetPrototype(TJSThread in_thrd, TJSObject in_context_object)
{
	return TJSContextObject_GetPrototype(in_thrd, in_context_object, SLIM_TKNAM_JSTOKEN_Array, SLIM_TKLEN_JSTOKEN_Array,
		JS_CONTEXT_ARRAY_PROTOTYPE);
}

#if 0
static slim_bool
TJSArrayObject_PutIndex(TJSThread in_thrd, TJSObject in_obj, slim_word in_i, TJSValue *in_v, slim_int in_attr)
{
	TFixedString fs;
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	fs = FixedString_NewUint(in_i);
	SLIM_FROM_POP();
	if (!fs) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}

	b = TJSArrayObject_Put(in_thrd, in_obj, fs, in_v, in_attr);
	TFixedString_Delete(fs);
	return b;
}

static slim_bool
TJSArrayObject_GetIndex(TJSThread in_thrd, TJSObject in_obj, slim_word in_i, TJSValue *out_v)
{
	TFixedString fs;
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	fs = FixedString_NewUint(in_i);
	SLIM_FROM_POP();
	if (fs) {
		b = TJSObject_Get(in_thrd, in_obj, fs, out_v);
		TFixedString_Delete(fs);
		return b;
	}
	return slim_false;
}
#endif

/*
	generic function. Accept objects of any classes. 
*/
/*
	reverse	obj[in_st], obj[in_st + 1], ..., obj[in_ed - 1]. 
*/
/*
	If ibind or ibind2 doesn't exist, ecma3a delete the property.
		mozilla set an undefined value. 
*/

static slim_bool
TJSArrayObject_ReverseItems(TJSThread in_thrd, TJSObject in_obj, slim_word in_st,
							slim_word in_ed)
{
	TListVisit visit;
	iTJSBind *ibind, *ibind2, bind2;
	TJSBindList *blist;
	slim_word i, i2;
	slim_pix pix, pix2;
	TFixedString fs2;
	TJSClass *classe;
	TJSContext cnt;
	cnt = TJSThread_Context(in_thrd);
	classe = TJSThread_JSClass(in_thrd);

	TJSBindCache_CleanObject(classe, in_obj);
	blist = &TJSObject_Lock(classe, in_obj)->fBindList;
	if (TJSBindList_BeginVisit(blist, slim_pix_nil, &visit)) {
		ibind = TJSBindList_VisitFirst(blist, &visit);
		for(; ibind != slim_nil; ibind = TJSBindList_VisitNext(blist, &visit)) {
			i = js_fs_to_index(ibind->fID, cnt);
			if (i == JS_ARRAY_INDEX_NIL || i < in_st || i >= in_ed)
				continue;
			i2 = in_st + (in_ed - i - 1);
			if (i == i2)
				continue;
			SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
			fs2 = FixedString_NewUint(i2);
			SLIM_FROM_POP();
			if (!fs2)
				goto memory_error;
			pix2 = TJSObject_FindBind(classe, in_obj, fs2);
			if (pix2) {
				ibind2 = TJSBindList_LocateItem(blist, pix2);
				if (i < i2)
					iTJSBind_Swap(ibind, ibind2);
				TJSBindList_UnlocateItem(blist, pix2);
				TFixedString_Delete(fs2);
			} else {
				bind2.fID = fs2;
				TJSValue_SetUndefined(&bind2.fValue);
				bind2.fAttribute = JS_A_DELETED;
				pix = TListVisit_CurrentPix(&visit);
				TJSBindList_EndVisit(blist, &visit);
				pix2 = TJSObject_AppendBind(classe, in_obj, &bind2);
				TJSBindList_BeginVisit(blist, pix, &visit);
				if (!pix2) {
					iTJSBind_Remove(&bind2);
					goto memory_error;
				} else if (i < i2) {
					iTJSBind_Swap(ibind, TJSBindList_LocateItem(blist, pix2));
					TJSBindList_UnlocateItem(blist, pix2);
				}
			}
		}
		TJSBindList_EndVisit(blist, &visit);
	}
	TJSObject_Unlock(classe, in_obj);
	return slim_true;
memory_error:
	TJSBindList_EndVisit(blist, &visit);
	TJSObject_Unlock(classe, in_obj);
	TJSThread_SetMemoryError(in_thrd);
	return slim_false;
}

/*
	generic function
	Copy items of in_src object to in_dst object. 

	For each i = in_st, ..., in_ed - 1, 
	if in_src has a 'i' property and in_dst doesn't have a 'i + in_offset' property, 
	set in_dst[i + in_offset] = in_src[i]. 

	in_copy	== slim_true	->	set in_dst[i + in_offset] = in_src[i];
	in_copy == slim_false	->	set in_dst[i + in_offset] = undefined;
*/

static slim_bool
TJSArrayObject_CopyItems(TJSThread in_thrd, TJSObject in_src, slim_word in_st,
							 slim_word in_ed, TJSObject in_dst, slim_word in_offset,
							 slim_bool in_copy)
{
	TListVisit visit;
	slim_word i;
	iTJSBind *ibind, bind, *ibind2;
	TFixedString fs2;
	slim_pix pix2;
	TJSBindList *slist, *dlist;
	TJSClass *classe;
	TJSContext cnt;
	slim_bool is_arguments_obj;
	TJSValue v, *vp;
	cnt = TJSThread_Context(in_thrd);
	classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(in_src != in_dst);

	TJSBindCache_CleanObject(classe, in_dst);
	dlist = &TJSObject_Lock(classe, in_dst)->fBindList;
	while(in_src) {
		TJSBindCache_CleanObject(classe, in_src);
		slist = &TJSObject_Lock(classe, in_src)->fBindList;
		if (TJSBindList_BeginVisit(slist, slim_pix_nil, &visit)) {
			is_arguments_obj = JSArgumentsConstructor_Instanceof(classe, in_src);
			ibind = TJSBindList_VisitFirst(slist, &visit);
			for(; ibind; ibind = TJSBindList_VisitNext(slist, &visit)) {
				if (iTJSBind_IsDeleted(ibind))
					continue;
				i = js_fs_to_index(ibind->fID, cnt);
				if (i == JS_ARRAY_INDEX_NIL || i < in_st || i >= in_ed)
					continue;
				SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
				if (in_offset == 0) {
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
					SLIM_ASSERT(ibind->fID != slim_nil);
#endif
					fs2 = FixedString_NewFS(ibind->fID);
				} else {
					fs2 = FixedString_NewUint(i + in_offset);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
					if (!fs2)
						goto memory_error0;
#endif
				}
				SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if (!fs2)
					goto memory_error0;
#endif
				pix2 = TJSObject_FindBind(classe, in_dst, fs2);
				if (pix2) {
					ibind2 = TJSBindList_LockItem(dlist, pix2);
					if (iTJSBind_IsDeleted(ibind2)) {
						ibind2->fAttribute = ibind->fAttribute;
						if (in_copy) {
							if (is_arguments_obj && TJSValue_IsLID(&ibind->fValue)) {
								TJSObject_InvokeGet(in_thrd, in_src, ibind->fID, JS_OBJECTGET_FLAG_NONE, &v);
								vp = &v;
							} else {
								vp = &ibind->fValue;
							}
							TJSValue_Use(vp, &ibind2->fValue);
							if (TJSValue_IsObj(vp))
								TJSObject_WriteBarrier(classe, in_dst, TJSValue_Obj(vp));
						} else {
							TJSValue_SetUndefined(&ibind2->fValue);
						}
					}
					TJSBindList_UnlockItem(dlist, pix2);
					TFixedString_Delete(fs2);
				} else {
					bind.fID = fs2;
					bind.fAttribute = ibind->fAttribute;
					if (in_copy) {
						if (is_arguments_obj && TJSValue_IsLID(&ibind->fValue)) {
							TJSObject_InvokeGet(in_thrd, in_src, ibind->fID, JS_OBJECTGET_FLAG_NONE, &v);
							vp = &v;
						} else {
							vp = &ibind->fValue;
						}
						TJSValue_Use(vp, &bind.fValue);
						if (TJSValue_IsObj(vp))
							TJSObject_WriteBarrier(classe, in_dst, TJSValue_Obj(vp));
					} else {
						TJSValue_SetUndefined(&bind.fValue);
					}
					if (!TJSObject_AppendBind(classe, in_dst, &bind)) {
						TJSValue_Delete(&bind.fValue);
						goto memory_error;
					}
				}
			}	/* end loop */
			TJSBindList_EndVisit(slist, &visit);
		}
		TJSObject_Unlock(classe, in_src);
		in_src = TJSObject_Prototype(classe, in_src);
	}
	TJSObject_Unlock(classe, in_dst);
	return slim_true;

memory_error:
	TFixedString_Delete(fs2);
memory_error0:
	TJSBindList_EndVisit(slist, &visit);
	TJSObject_Unlock(classe, in_src);
	TJSObject_Unlock(classe, in_dst);
	TJSThread_SetMemoryError(in_thrd);
	return slim_false;
}

/*
*/

static slim_bool
TJSArrayObject_ConcatItems(TJSThread in_thrd, TJSObject in_dst, slim_word in_len,
						 TJSObject in_src, slim_word in_st, slim_word in_ed)
{
	return TJSArrayObject_CopyItems(in_thrd, in_src, in_st, in_ed,
		in_dst, in_len - in_st, slim_true);
}

static slim_bool
TJSArrayObject_ConcatPrototype(TJSThread in_thrd, TJSObject in_obj, slim_word in_st,
							   slim_word in_ed)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	return TJSArrayObject_CopyItems(in_thrd, TJSObject_Prototype(classe, in_obj),
		in_st, in_ed, in_obj, 0, slim_true);
}

static slim_bool
TJSArrayObject_MaskPrototype(TJSThread in_thrd, TJSObject in_obj, slim_word in_st,
							 slim_word in_ed)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	return TJSArrayObject_CopyItems(in_thrd, TJSObject_Prototype(classe, in_obj),
		in_st, in_ed, in_obj, 0, slim_false);
}

/* generic */
/*
	concat TJSRegArray's items to in_obj. 

	set in_obj[in_len    ] = reg[in_st    ],
	set in_obj[in_len + 1] = reg[in_st + 1],
	...
	set in_obj[in_len + n - 1] = reg[in_ed - 1], where n = in_ed - in_st. 
*/

static slim_bool
TJSArrayObject_ConcatReg(TJSThread in_thrd, TJSObject in_obj, slim_word in_len,
						 TJSRegArray *in_reg, slim_int in_st, slim_int in_ed)
{
	slim_int len;
	TJSRegArrayVisit visit;

	len = TJSRegArray_BeginVisit(in_reg, in_st, &visit);
	SLIM_ASSERT(in_ed <= len);
	for(;in_st < in_ed; in_st++) {
		if (!TJSObject_InvokePutIndex(in_thrd, in_obj, in_len++,
			TJSRegArray_VisitAt(in_reg, in_st, &visit)))
			break;
	}
	if (len > 0)
		TJSRegArray_EndVisit(in_reg, &visit);
	return in_st == in_ed;
}

TJSObject
JSArrayObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSValue v;
	TJSObject obj, array_prototype;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	array_prototype = JSArrayConstructor_GetPrototype(in_thrd, in_context_object);
	obj = JSObject_New(in_thrd, in_state);
	if (!obj)
		return obj;
	TJSObject_SetClass(classe, obj, classe->fJSArrayObjectClass);
	TJSObject_SetPrototype(classe, obj, array_prototype);
	TJSValue_SetLength(&v, 0, TJSThread_Context(in_thrd));
	if (TJSObject_Put(in_thrd, obj, classe->fFS_length, &v, JS_A_DONTENUM | JS_A_DONTDELETE))
		return obj;

	TJSObject_GCUnlock(classe, obj);
	return js_obj_nil;
}

/* Array */

void
TJSGlobalObject_Array(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	slim_int argc;
	TJSValue v;
	TJSClass *classe;
	TJSObject context_object;
	classe = TJSThread_JSClass(in_thrd);

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	in_this = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
	if (!in_this)
		return;

	argc = TJSRegArray_Length(in_reg);
	if (argc == 1) {
		TJSRegArray_GetItem(in_reg, 0, &v);
		if (TJSValue_IsNumber(&v)) {
			if (TJSValue_ToLength(&v, TJSThread_Context(in_thrd), slim_nil)) {
				if (!TJSObject_Put(in_thrd, in_this, classe->fFS_length, &v, JS_A_DONTENUM | JS_A_DONTDELETE))
					goto memory_error;
				goto exit_array;
			} else {
				TJSThread_SetRangeError_Length(in_thrd);
				goto memory_error;
			}
		}
	}

	if (!TJSArrayObject_ConcatReg(in_thrd, in_this, 0, in_reg, 0, argc))
		goto memory_error;
exit_array:
	TJSThread_ReturnSetObj(in_thrd, in_this);
memory_error:
	TJSObject_GCUnlock(classe, in_this);
}

/* Array.prototype */

void
TJSArrayPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	if (TJSThread_FrameUserState(in_thrd) == JS_FRAME_USERSTATE_INIT) /* first time */
		TJSRegArray_MakeEmpty(in_reg);

	TJSArrayPrototype_join(in_thrd, in_this, in_function, in_reg);
}

void
TJSArrayPrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	TJSArrayPrototype_toString(in_thrd, in_this, in_function, in_reg);
}

/* generic */

/*
	if (in_v is an array-object) {
		set in_a[*inout_n    ] = in_v[0];
		set in_a[*inout_n + 1] = in_v[1];
		...
	} else
		set in_a[*inout_n] = in_v
*/

static slim_word
TJSArrayObject_Expand(TJSClass *in_class, TJSThread in_thrd, TJSObject in_a,
					  slim_word *inout_n, TJSValue *in_v)
{
	TJSObject e;
	slim_word len;

	if (TJSValue_IsObj(in_v) &&
		JSArrayConstructor_Instanceof(in_class, e = TJSValue_Obj(in_v))) {
		len = TJSArrayObject_GetLength(in_thrd, e);
		if (!TJSArrayObject_ConcatItems(in_thrd, in_a, *inout_n, e, 0, len))
			goto memory_error;
		*inout_n += len;
	} else {
		if (!TJSObject_InvokePutIndex(in_thrd, in_a, *inout_n, in_v))
			goto memory_error;
		++*inout_n;
	}
	return slim_true;
memory_error:
	return slim_false;
}

/* generic */

void
TJSArrayPrototype_concat(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	TJSObject obj, context_object;
	TJSValue v;
	slim_word n, i;
	slim_int len;
	TJSRegArrayVisit visit;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	obj = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
	if (!obj)
		return;
	TJSValue_SetObj(&v, classe, in_this);
	n = 0;
	if (!TJSArrayObject_Expand(classe, in_thrd, obj, &n, &v))
		goto memory_error;
	len = TJSRegArray_BeginVisit(in_reg, 0, &visit);
	for(i = 0; i < len; i++) {
		if (!TJSArrayObject_Expand(classe, in_thrd, obj, &n, TJSRegArray_VisitAt(in_reg, i, &visit)))
			goto memory_error2;
	}
	if (len > 0) TJSRegArray_EndVisit(in_reg, &visit);
	TJSObject_InvokePutLength(in_thrd, obj, n);
	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	return;

memory_error2:
	if (len > 0) TJSRegArray_EndVisit(in_reg, &visit);
memory_error:
	TJSObject_GCUnlock(classe, obj);
}

static void
jsarray_join_delete_proc(TJSThread in_thrd, slim_opaque *in_userdata)
{
	TJSString str;

	str = (TJSString)in_userdata[2];
	SLIM_ASSERT(str != slim_nil);
	TJSString_Delete(str);
}

#define JS_ARRAY_JOIN_STATE_CONVERT (JS_FRAME_USERSTATE_USERUSE + 0)
#define JS_ARRAY_JOIN_STATE_CONTINUE (JS_FRAME_USERSTATE_USERUSE + 1)

void
TJSArrayPrototype_join(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word i, len;
	TJSValue v;
	TJSString str, sep, tmp;
	TJSStringFormatCookie cookie;
	slim_bool b;
	slim_int t, state;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop;
#endif

	state = TJSThread_FrameUserState(in_thrd);
	switch(state) {
	case JS_FRAME_USERSTATE_INIT:
		/* first time */
		/* seperator */
		sep = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 0, SLIM_T(","), 1);
		if (!sep)
			return;

		/* avoid loops of array objects */
		if (TJSThread_CheckRecursion(in_thrd, in_this, in_function)) {
			TJSThread_ReturnPutSS(in_thrd, slim_nil, 0);
			return;
		}

		if (!TJSRegArray_SetLength(in_reg, 1)) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}

		/* buffer */
		str = JSString_NewSS(slim_nil, 0);
		if (!str) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		TJSString_StartFormat(str, &cookie);
		i = 0;
		break;
	case JS_ARRAY_JOIN_STATE_CONVERT:
		SLIM_ASSERT(TJSRegArray_Length(in_reg) == 2);
		tmp = TJSRegArray_ToString(in_thrd, in_reg, 1);
		if (!tmp)
			return;
		i = (slim_int)TJSThread_FrameUserData(in_thrd, 1);
		str = (TJSString)TJSThread_FrameUserData(in_thrd, 2);
		TJSThread_SetFrameUserDataDeleteProc(in_thrd, slim_nil);

		TJSString_StartFormat(str, &cookie);
		b = TJSString_FormatJS(str, &cookie, tmp);
		if (!b)
			goto memory_error;
		TJSRegArray_TidyLast(in_reg);

		sep = TJSValue_JS(TJSRegArray_LocateItem(in_reg, 0));
		TJSRegArray_UnlocateItem(in_reg, 0);
		break;
	case JS_ARRAY_JOIN_STATE_CONTINUE:
		i = (slim_int)TJSThread_FrameUserData(in_thrd, 1);
		str = (TJSString)TJSThread_FrameUserData(in_thrd, 2);
		TJSThread_SetFrameUserDataDeleteProc(in_thrd, slim_nil);

		TJSString_StartFormat(str, &cookie);

		sep = TJSValue_JS(TJSRegArray_LocateItem(in_reg, 0));
		TJSRegArray_UnlocateItem(in_reg, 0);
		break;
	default:
		SLIM_ASSERT(slim_false);
		i = 0;
		str = slim_nil;
		sep = slim_nil;
	}
	len = TJSArrayObject_GetLength(in_thrd, in_this);

	t = slimGetTickCount() + TJSThread_MaxStayTime(in_thrd);
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	loop = 0;
#endif
	for(; i < len; i++) {
		if (i > 0 && !TJSString_FormatJS(str, &cookie, sep))
			goto memory_error;
		TJSObject_InvokeGetIndex(in_thrd, in_this, i, &v);
		if (TJSValue_IsObj(&v)) {
			TJSString_EndFormat(str, &cookie);
			TJSThread_SetFrameUserState(in_thrd, JS_ARRAY_JOIN_STATE_CONVERT);
			TJSThread_SetFrameUserData(in_thrd, 1, (slim_opaque)(i + 1));
			TJSThread_SetFrameUserData(in_thrd, 2, (slim_opaque)str);
			TJSThread_SetFrameUserDataDeleteProc(in_thrd, jsarray_join_delete_proc);
			in_reg->fDVCookie = 1 * 2;
			/* No error check needs. */
			TJSRegArray_Put(in_thrd, in_reg, &v);
			SLIM_ASSERT(TJSRegArray_Length(in_reg) == 2);
			return;
		} else if (!TJSValue_IsUndefined(&v) && !TJSValue_IsNull(&v)) {
			b = TJSString_FormatTJSValue(str, &cookie, &v);
			TJSValue_DeleteNTS(&v);
			if (!b)
				goto memory_error;
		}
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		if ((loop++ & SLIM_TICKYIELD_MASK) != 0)
			continue;
#endif
		if (slimGetTickCount() - t > 0) {
			TJSString_EndFormat(str, &cookie);
			TJSThread_SetFrameUserState(in_thrd, JS_ARRAY_JOIN_STATE_CONTINUE);
			TJSThread_SetFrameUserData(in_thrd, 1, (slim_opaque)(i + 1));
			TJSThread_SetFrameUserData(in_thrd, 2, (slim_opaque)str);
			TJSThread_SetFrameUserDataDeleteProc(in_thrd, jsarray_join_delete_proc);
			TJSThread_WouldBlock(in_thrd);
			return;
		}
	}
	TJSString_EndFormat(str, &cookie);
	TJSValue_SetJS(&v, str);
	SLIM_ASSERT(TJSThread_FrameUserDataDeleteProc(in_thrd) == slim_nil);
	TJSThread_ReturnSet(in_thrd, &v);
	return;

memory_error:
	TJSString_EndFormat(str, &cookie);
	TJSString_Delete(str);
	SLIM_ASSERT(TJSThread_FrameUserDataDeleteProc(in_thrd) == slim_nil);
	TJSThread_SetMemoryError(in_thrd);
}

/*
	Note:
	pop is generic.
	It does not require that its this value be an Array object. 
 */

void
TJSArrayPrototype_pop(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word len;
	TJSValue v;

	len = TJSArrayObject_GetLength(in_thrd, in_this);
	if (len == 0) {
		TJSRegArray_MakeEmpty(in_reg);
	} else {
		TJSObject_InvokeGetIndex(in_thrd, in_this, --len, &v);
		if (TJSRegArray_Put(in_thrd, in_reg, &v) == -1)
			return;	/* set return value */
		TJSObject_InvokeDeleteIndex(in_thrd, in_this, len);
	}
	TJSObject_InvokePutLength(in_thrd, in_this, len);
	TJSThread_Return(in_thrd);	/* return arg[len - 1];*/
}

/*
	push is generic;
 */
void
TJSArrayPrototype_push(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word len;
	slim_int argc;
	TJSValue v;

	len = TJSArrayObject_GetLength(in_thrd, in_this);
	argc = TJSRegArray_Length(in_reg);

	if (!TJSArrayObject_ConcatReg(in_thrd, in_this, len, in_reg, 0, argc))
		return;
	TJSObject_InvokePutLength(in_thrd, in_this, len + argc);
	TJSValue_SetLength(&v, len + argc, TJSThread_Context(in_thrd));
	TJSThread_ReturnSet(in_thrd, &v);
}

/*
	reverse is generic;
	Time ... O(n ^ 2).
		n is the number of this's elements. 
		l is this.length
 */
void
TJSArrayPrototype_reverse(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word n;
	n = TJSArrayObject_GetLength(in_thrd, in_this);
	if (!TJSArrayObject_ConcatPrototype(in_thrd, in_this, 0, n))
		return;
	if (!TJSArrayObject_ReverseItems(in_thrd, in_this, 0, n))
		return;
	if (!TJSArrayObject_MaskPrototype(in_thrd, in_this, 0, n))
		return;
	TJSThread_ReturnSetObj(in_thrd, in_this);
}

/*
	shift is generic
	Time ... O(n ^ 2).
		n is the number of this's elements. 
		l is this.length
*/

void
TJSArrayPrototype_shift(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word len;
	TJSValue v;

	len = TJSArrayObject_GetLength(in_thrd, in_this);
	if (len == 0) {
		TJSRegArray_MakeEmpty(in_reg);
	} else {
		if (!TJSArrayObject_ConcatPrototype(in_thrd, in_this, 0, len))
			return;
		if (!TJSArrayObject_ReverseItems(in_thrd, in_this, 1, len))
			return;
		if (!TJSArrayObject_ReverseItems(in_thrd, in_this, 0, len))
			return;
		if (!TJSArrayObject_MaskPrototype(in_thrd, in_this, 0, len))
			return;
		/* set a return value, in_this[len - 1] */
		TJSObject_InvokeGetIndex(in_thrd, in_this, len - 1, &v);
		if (TJSRegArray_Put(in_thrd, in_reg, &v) == -1)
			return;
		/* Because in_this may not be an array object,
			len - 1 must be deleted. 
		 */
		TJSObject_InvokeDeleteIndex(in_thrd, in_this, len - 1);
		len--;
	}
	TJSObject_InvokePutLength(in_thrd, in_this, len);
	/* return the last value of TJSRegArray */
	TJSThread_Return(in_thrd);
}

/* generic function */

void
TJSArrayPrototype_slice(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word len, st, ed, n;
	TJSValue v0, v1;
#ifdef CONFIG_USE_CSS_ARRAY_SLICE_PIERIS_238057
	slim_word k;
	TJSValue vk;
#endif /* CONFIG_USE_CSS_ARRAY_SLICE_PIERIS_238057 */
	TJSObject obj, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v0))
		return;
	TJSRegArray_GetItem(in_reg, 1, &v1);
	if (!TJSValue_IsUndefined(&v1)) {
		if (!TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v1))
			return;
	}

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	obj = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
	if (!obj)
		return;

	len = TJSArrayObject_GetLength(in_thrd, in_this);
	TJSValue_ToInteger(&v0, TJSThread_Context(in_thrd), &v0);
	st = TJSValue_NormalizeIndex(&v0, len);
	if (!TJSValue_IsUndefined(&v1)) {
		TJSValue_ToInteger(&v1, TJSThread_Context(in_thrd), &v1);
		ed = TJSValue_NormalizeIndex(&v1, len);
	} else {
		ed = len;
	}
	n = 0;
#ifdef CONFIG_USE_CSS_ARRAY_SLICE_PIERIS_238057
	if (JSArrayConstructor_Instanceof(classe, in_this)) {
		if (st < ed) {
			if (!TJSArrayObject_ConcatItems(in_thrd, obj, 0, in_this, st, ed))
				goto memory_error;
			n = ed - st;
			if (!TJSArrayObject_MaskPrototype(in_thrd, obj, 0, n))
				goto memory_error;
		}
	} else {
		for (k = st; k < ed; k++) {
			if (TJSObject_InvokeGetIndex(in_thrd, in_this, k, &vk)) {
				if (!TJSObject_InvokePutIndex(in_thrd, obj, n, &vk))
					goto memory_error;
			}
			n++;
		}
	}
#else /* CONFIG_USE_CSS_ARRAY_SLICE_PIERIS_238057 */
	if (st < ed) {
		if (!TJSArrayObject_ConcatItems(in_thrd, obj, 0, in_this, st, ed))
			goto memory_error;
		n = ed - st;
		if (!TJSArrayObject_MaskPrototype(in_thrd, obj, 0, n))
			goto memory_error;
	}
#endif /* CONFIG_USE_CSS_ARRAY_SLICE_PIERIS_238057 */
	TJSObject_InvokePutLength(in_thrd, obj, n);
	TJSThread_ReturnSetObj(in_thrd, obj);
memory_error:
	TJSObject_GCUnlock(classe, obj);
}

/* TJSSortItem */

struct TJSSortItem_ {
	slim_bool fFound;
	TJSValue fValue;
	TJSString fConvertedString;
};
typedef struct TJSSortItem_ TJSSortItem;

static void
TJSSortItem_Initialize(TJSSortItem *self)
{
	slim_memset(self, 0, sizeof(TJSSortItem));
}

static void
TJSSortItem_SetValue(TJSSortItem *self, slim_bool in_found, TJSValue *in_value)
{
	SLIM_ASSERT(self->fConvertedString == slim_nil);
	self->fFound = in_found;
	if (self->fFound) {
		TJSValue_Use(in_value, &self->fValue);
		if (TJSValue_IsObj(&self->fValue)) {
			TJSObject_GCLock(TJSValue_ObjClass(&self->fValue), TJSValue_Obj(&self->fValue));
		}
	} else {
		TJSValue_SetUndefined(&self->fValue);
	}
}

static void
TJSSortItem_MakeEmpty(TJSSortItem *self)
{
	if (self->fConvertedString) {
		TJSString_Delete(self->fConvertedString);
		self->fConvertedString = slim_nil;
	}
	if (self->fFound) {
		if (TJSValue_IsObj(&self->fValue)) {
			TJSObject_GCUnlock(TJSValue_ObjClass(&self->fValue), TJSValue_Obj(&self->fValue));
		}
		TJSValue_Delete(&self->fValue);
		self->fFound = slim_false;
	}
}

/* TJSSortConvertContext */

enum {
	JS_CONVERTSTATE_INIT,
	JS_CONVERTSTATE_YIELD_TOSTRING,
	JS_CONVERTSTATE_DONE,
	JS_CONVERTSTATE_NOMEM
};

struct TJSSortConvertContext_ {
	slim_int fConvertState;
};
typedef struct TJSSortConvertContext_ TJSSortConvertContext;


static void
TJSSortConvertContext_Initialize(TJSSortConvertContext *self)
{
	slim_memset(self, 0, sizeof(TJSSortConvertContext));
}

static void
TJSSortConvertContext_Finalize(TJSSortConvertContext *self)
{
}

static void
TJSSortConvertContext_Start(TJSSortConvertContext *self)
{
	self->fConvertState = JS_CONVERTSTATE_INIT;
}

static slim_int
TJSSortConvertContext_Convert(TJSSortConvertContext *self, TJSThread in_thread, TJSRegArray *in_reg, TJSSortItem *inout_item)
{
	slim_bool ok;
	TJSString string;

	SLIM_ASSERT(inout_item->fConvertedString == slim_nil);
	switch (self->fConvertState) {
	case JS_CONVERTSTATE_INIT:
		if (TJSValue_IsUndefined(&inout_item->fValue)) {
			self->fConvertState = JS_CONVERTSTATE_DONE;
			return SLIM_E_OK;
		} else if (!TJSValue_IsObj(&inout_item->fValue)) {
			string = TJSValue_ToString(&inout_item->fValue);
			if (!string) {
				TJSThread_SetMemoryError(in_thread);
				return SLIM_E_NOMEM;
			}
			inout_item->fConvertedString = string;
			self->fConvertState = JS_CONVERTSTATE_DONE;
			return SLIM_E_OK;
		}
		SLIM_ASSERT(TJSRegArray_Length(in_reg) == 2);
		ok = (TJSRegArray_Put(in_thread, in_reg, &inout_item->fValue) >= 0);
		if (!ok) {
			self->fConvertState = JS_CONVERTSTATE_NOMEM;
			return SLIM_E_NOMEM;
		}
		SLIM_ASSERT(TJSRegArray_Length(in_reg) == 3);
		in_reg->fDVCookie = 2 * 2; /* convert in_reg[2] */
		/* fall through */
	case JS_CONVERTSTATE_YIELD_TOSTRING:
		string = TJSRegArray_ToString(in_thread, in_reg, 2);
		if (!string) {
			self->fConvertState = JS_CONVERTSTATE_YIELD_TOSTRING;
			return SLIM_E_IOSLEEP;
		}
		/* move string */
		inout_item->fConvertedString = string;
		TJSRegArray_RemoveLast(in_reg);
		self->fConvertState = JS_CONVERTSTATE_DONE;
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}
}

/* TJSSortCompareContext */

enum {
	JS_SORTCOMPARE_STATE_INITIALIZE,
	JS_SORTCOMPARE_STATE_TONUMBER,
	JS_SORTCOMPARE_STATE_DONE,
	JS_SORTCOMPARE_STATE_NOMEM,
	JS_SORTCOMPARE_STATES
};

struct TJSSortCompareContext_ {
	slim_int fCompareState;
};
typedef struct TJSSortCompareContext_ TJSSortCompareContext;

static void
TJSSortCompareContext_Initialize(TJSSortCompareContext *self)
{
	slim_memset(self, 0, sizeof(TJSSortCompareContext));
}

static void
TJSSortCompareContext_Finalize(TJSSortCompareContext *self)
{
}

static void
TJSSortCompareContext_Start(TJSSortCompareContext *self)
{
	self->fCompareState = JS_SORTCOMPARE_STATE_INITIALIZE;
}

static slim_int
TJSSortCompareContext_Compare(TJSSortCompareContext *self, TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg,
	TJSSortItem *in_item_0, TJSSortItem *in_item_1, slim_int *out_diff)
{
	slim_int diff;
	slim_int charset;
	TJSValue value;
	slim_bool ok;

	switch (self->fCompareState) {
	case JS_SORTCOMPARE_STATE_INITIALIZE:
		if (!in_item_0->fFound || !in_item_1->fFound) {
			if (in_item_0->fFound) {
				diff = -1;	/* found < not found */
			} else if (in_item_1->fFound) {
				diff = 1;	/* not found > found */
			} else {
				diff = 0;	/* not found == not found */
			}
			*out_diff = diff;
			self->fCompareState = JS_SORTCOMPARE_STATE_DONE;
			return SLIM_E_OK;
		}
		if (TJSValue_IsUndefined(&in_item_0->fValue) || TJSValue_IsUndefined(&in_item_1->fValue)) {
			if (!TJSValue_IsUndefined(&in_item_0->fValue)) {
				diff = -1;	/* none undefined value < undefined value */
			} else if (!TJSValue_IsUndefined(&in_item_1->fValue)) {
				diff = 1;	/* undefined value > none undefined value */
			} else {
				diff = 0;
			}
			*out_diff = diff;
			self->fCompareState = JS_SORTCOMPARE_STATE_DONE;
			return SLIM_E_OK;
		}
		if (in_function == slim_nil) {
			charset = TJSThread_CharSet(in_thread);
			*out_diff = TJSString_CollateJS(in_item_0->fConvertedString, in_item_1->fConvertedString, charset);
			self->fCompareState = JS_SORTCOMPARE_STATE_DONE;
			return SLIM_E_OK;
		}

		/* call compareFunction(item0, item1) */
		/* set arguments */
		if (TJSRegArray_Put(in_thread, in_reg, &in_item_0->fValue) == -1) {
			self->fCompareState = JS_SORTCOMPARE_STATE_NOMEM;
			return SLIM_E_NOMEM;
		}
		if (TJSRegArray_Put(in_thread, in_reg, &in_item_1->fValue) == -1) {
			self->fCompareState = JS_SORTCOMPARE_STATE_NOMEM;
			return SLIM_E_NOMEM;
		}
		in_reg->fDVCookie = 1 * 2; /* convert arg[1] */
		in_reg->fArgc = 2;	/* # of arguments */
		in_reg->fRet = 1;	/* the position that return value will be set */
		in_reg->fRefSize = 1;
		TJSThread_EndVisitCode(in_thread);
		ok = TJSFunctionObject_InvokeCall(in_thread, in_this, in_function, in_reg);
		TJSThread_BeginVisitCode(in_thread);
		if (!ok) {
			self->fCompareState = JS_SORTCOMPARE_STATE_NOMEM;
			return SLIM_E_NOMEM;
		}
		self->fCompareState = JS_SORTCOMPARE_STATE_TONUMBER;
		return SLIM_E_IOSLEEP;

	case JS_SORTCOMPARE_STATE_TONUMBER:
		SLIM_ASSERT(TJSRegArray_Length(in_reg) == 2);
		/* convert the return value of the compare function to number type */
		if (!TJSRegArray_ToNumber(in_thread, in_reg, 1, &value)) {
			return SLIM_E_IOSLEEP;
		}
		*out_diff = TJSValue_Sign(&value, TJSThread_Context(in_thread));
		self->fCompareState = JS_SORTCOMPARE_STATE_DONE;
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}
}

/* TJSQuickSortContext */

enum {
	JS_QUICKSORT_STATE_INITIALIZE,
	JS_QUICKSORT_STATE_GET_PIVOT,
	JS_QUICKSORT_STATE_CONVERT_PIVOT,
	JS_QUICKSORT_STATE_GET_I,
	JS_QUICKSORT_STATE_CONVERT_I,
	JS_QUICKSORT_STATE_COMPARE_I,
	JS_QUICKSORT_STATE_GET_J,
	JS_QUICKSORT_STATE_CONVERT_J,
	JS_QUICKSORT_STATE_COMPARE_J,
	JS_QUICKSORT_STATE_CONTINUE,
	JS_QUICKSORT_STATE_DONE,
	JS_QUICKSORT_STATE_NOMEM,
	JS_QUICKSORT_STATES
};

#define JS_QUICKSORT_MAX_STACK_DEPTH (32)
#define JS_QUICKSORT_MAX_LOOPCOUNT (100)
#define JS_QUICKSORT_DIVIDE_THRESHOLD (8)

struct TJSSortRange_ {
	slim_word fLeft;
	slim_word fRight;
	slim_int fDivide;
};
typedef struct TJSSortRange_ TJSSortRange;

struct TJSQuickSortContext_ {
	slim_int fSortState;
	slim_word fLength;
	slim_word fLeft;
	slim_word fRight;
	slim_int fDivide;
	slim_word fPivotIndex;
	slim_word fI;
	slim_word fJ;
	TJSSortItem fItemPivot;
	TJSSortItem fItemI;
	TJSSortItem fItemJ;
	slim_int fCompareResult;
	TJSObject fCompareFunction;
	TJSSortRange fStack[JS_QUICKSORT_MAX_STACK_DEPTH];
	slim_int fDepth;
	TJSSortConvertContext fConvertContext;
	TJSSortCompareContext fCompareContext;
	slim_bool fRandom;
};
typedef struct TJSQuickSortContext_ TJSQuickSortContext;

static void
TJSQuickSortContext_Initialize(TJSQuickSortContext *self)
{
	slim_memset(self, 0, sizeof(TJSQuickSortContext));
	TJSSortItem_Initialize(&self->fItemPivot);
	TJSSortItem_Initialize(&self->fItemI);
	TJSSortItem_Initialize(&self->fItemJ);
	TJSSortConvertContext_Initialize(&self->fConvertContext);
	TJSSortCompareContext_Initialize(&self->fCompareContext);
}

static void
TJSQuickSortContext_Finalize(TJSQuickSortContext *self)
{
	TJSSortCompareContext_Finalize(&self->fCompareContext);
	TJSSortConvertContext_Finalize(&self->fConvertContext);
	TJSSortItem_MakeEmpty(&self->fItemPivot);
	TJSSortItem_MakeEmpty(&self->fItemI);
	TJSSortItem_MakeEmpty(&self->fItemJ);
}

static void
TJSQuickSortContext_Start(TJSQuickSortContext *self, TJSThread in_thread, TJSObject in_this, TJSObject in_compare_function)
{
	self->fLength = TJSArrayObject_GetLength(in_thread, in_this);
	self->fSortState = JS_QUICKSORT_STATE_INITIALIZE;
	self->fDepth = 0;
	self->fCompareFunction = in_compare_function;
	self->fLeft = 0;
	self->fRight = self->fLength;
	self->fDivide = 0;
	self->fRandom = slim_false;
}

static slim_int
TJSQuickSortContext_Sort(TJSQuickSortContext *self, TJSThread in_thread, TJSObject in_this, TJSRegArray *in_reg)
{
	TJSSortRange *top;
	slim_bool found;
	TJSValue value;
	slim_int err, loopcount = JS_QUICKSORT_MAX_LOOPCOUNT;

	switch (self->fSortState) {
	case JS_QUICKSORT_STATE_GET_PIVOT:
		goto get_pivot;
	case JS_QUICKSORT_STATE_CONVERT_PIVOT:
		goto convert_pivot;
	case JS_QUICKSORT_STATE_GET_I:
		goto get_i;
	case JS_QUICKSORT_STATE_CONVERT_I:
		goto convert_i;
	case JS_QUICKSORT_STATE_COMPARE_I:
		goto compare_i;
	case JS_QUICKSORT_STATE_GET_J:
		goto get_j;
	case  JS_QUICKSORT_STATE_CONVERT_J:
		goto convert_j;
	case JS_QUICKSORT_STATE_COMPARE_J:
		goto compare_j;
	default:
		SLIM_ASSERT(self->fSortState == JS_QUICKSORT_STATE_INITIALIZE);
		break;
	}

	for (;;) {
		SLIM_ASSERT(self->fLeft <= self->fRight);
		if (self->fRight - self->fLeft <= 1) {
			if (self->fDepth <= 0)
				break;
			self->fDepth--;
			top = &self->fStack[self->fDepth];
			self->fLeft = top->fLeft;
			self->fRight = top->fRight;
			self->fDivide = top->fDivide;
			SLIM_ASSERT(self->fLeft <= self->fRight);
			SLIM_ASSERT(self->fRight - self->fLeft > 1);
			if (!self->fRandom && self->fDivide >= JS_QUICKSORT_DIVIDE_THRESHOLD) {
				if ((self->fRight - self->fLeft) >= self->fLength / 2) {
					self->fRandom = slim_true;
				}
			}
		}
		if (self->fRandom)
			self->fPivotIndex = self->fLeft + slim_random(self->fRight - self->fLeft);
		else 
			self->fPivotIndex = self->fLeft + (self->fRight - self->fLeft) / 2;
get_pivot:
		found = TJSObject_InvokeGetIndex(in_thread, in_this, self->fPivotIndex, &value);
		if (TJSThread_CheckBreakProgress(in_thread)) {
			self->fSortState = JS_QUICKSORT_STATE_GET_PIVOT;
			return SLIM_E_IOSLEEP;
		}
		TJSSortItem_SetValue(&self->fItemPivot, found, &value);
		if (self->fCompareFunction == slim_nil) {
			TJSSortConvertContext_Start(&self->fConvertContext);
convert_pivot:
			err = TJSSortConvertContext_Convert(&self->fConvertContext, in_thread, in_reg, &self->fItemPivot);
			if (err != SLIM_E_OK) {
				self->fSortState = JS_QUICKSORT_STATE_CONVERT_PIVOT;
				return err;
			}
		}
		self->fI = self->fLeft;
		self->fJ = self->fRight - 1;
		for (;;) {
			for (;;) {
				if (--loopcount < 0) {
					self->fSortState = JS_QUICKSORT_STATE_GET_I;
					return SLIM_E_WOULDBLOCK;
				}
get_i:
				found = TJSObject_InvokeGetIndex(in_thread, in_this, self->fI, &value);
				if (TJSThread_CheckBreakProgress(in_thread)) {
					self->fSortState = JS_QUICKSORT_STATE_GET_I;
					return SLIM_E_IOSLEEP;
				}
				TJSSortItem_SetValue(&self->fItemI, found, &value);
				if (self->fCompareFunction == slim_nil) {
					TJSSortConvertContext_Start(&self->fConvertContext);
convert_i:
					err = TJSSortConvertContext_Convert(&self->fConvertContext, in_thread, in_reg, &self->fItemI);
					if (err != SLIM_E_OK) {
						self->fSortState = JS_QUICKSORT_STATE_CONVERT_I;
						return err;
					}
				}
				TJSSortCompareContext_Start(&self->fCompareContext);
compare_i:
				err = TJSSortCompareContext_Compare(&self->fCompareContext, in_thread, in_this, self->fCompareFunction, in_reg,
					&self->fItemI, &self->fItemPivot, &self->fCompareResult);
				if (err != SLIM_E_OK) {
					self->fSortState = JS_QUICKSORT_STATE_COMPARE_I;
					return err;
				}
				if (self->fCompareResult >= 0) {
					break;
				}
				if ((self->fI + 1 == self->fRight) || (self->fI == self->fJ + 1)) {
					/* Assumption for quick sorting has not been approved. */
					SLIM_TRACE();
					goto exit;
				}
				self->fI++;
				TJSSortItem_MakeEmpty(&self->fItemI);
			}
			for (;;) {
				if (--loopcount < 0) {
					self->fSortState = JS_QUICKSORT_STATE_GET_J;
					return SLIM_E_WOULDBLOCK;
				}
get_j:
				found = TJSObject_InvokeGetIndex(in_thread, in_this, self->fJ, &value);
				if (TJSThread_CheckBreakProgress(in_thread)) {
					self->fSortState = JS_QUICKSORT_STATE_GET_J;
					return SLIM_E_IOSLEEP;
				}
				TJSSortItem_SetValue(&self->fItemJ, found, &value);
				if (self->fCompareFunction == slim_nil) {
					TJSSortConvertContext_Start(&self->fConvertContext);
convert_j:
					err = TJSSortConvertContext_Convert(&self->fConvertContext, in_thread, in_reg, &self->fItemJ);
					if (err != SLIM_E_OK) {
						self->fSortState = JS_QUICKSORT_STATE_CONVERT_J;
						return err;
					}
				}
				TJSSortCompareContext_Start(&self->fCompareContext);
compare_j:
				err = TJSSortCompareContext_Compare(&self->fCompareContext, in_thread, in_this, self->fCompareFunction, in_reg,
					&self->fItemPivot, &self->fItemJ, &self->fCompareResult);
				if (err != SLIM_E_OK) {
					self->fSortState = JS_QUICKSORT_STATE_COMPARE_J;
					return err;
				}
				if (self->fCompareResult >= 0) {
					break;
				}
				if ((self->fJ == self->fLeft) || (self->fJ + 1 == self->fI)) {
					/* Assumption for quick sorting has not been approved. */
					SLIM_TRACE();
					goto exit;
				}
				self->fJ--;
				SLIM_ASSERT(self->fJ != JS_ARRAY_INDEX_NIL);
				TJSSortItem_MakeEmpty(&self->fItemJ);
			}
			if (self->fI >= self->fJ)
				break;
			/* swap i, j */
			if (self->fItemJ.fFound) {
				if (!TJSObject_InvokePutIndex(in_thread, in_this, self->fI, &self->fItemJ.fValue)) {
					self->fSortState = JS_QUICKSORT_STATE_NOMEM;
					return SLIM_E_NOMEM;
				}
			} else if (self->fItemI.fFound) {
				TJSObject_InvokeDeleteIndex(in_thread, in_this, self->fI);
			}
			if (self->fItemI.fFound) {
				if (!TJSObject_InvokePutIndex(in_thread, in_this, self->fJ, &self->fItemI.fValue)) {
					self->fSortState = JS_QUICKSORT_STATE_NOMEM;
					return SLIM_E_NOMEM;
				}
			} else if (self->fItemJ.fFound) {
				TJSObject_InvokeDeleteIndex(in_thread, in_this, self->fJ);
			}
			TJSSortItem_MakeEmpty(&self->fItemI);
			TJSSortItem_MakeEmpty(&self->fItemJ);
			self->fI++;
			self->fJ--;
			SLIM_ASSERT(self->fI != JS_ARRAY_INDEX_NIL);
			SLIM_ASSERT(self->fJ != JS_ARRAY_INDEX_NIL);
		}
		self->fJ++;
		self->fDivide++;
		/* [left, right) -> [left, i) + [j, right) */
		if (!self->fItemPivot.fFound) {
			/* ignore [j, self->fRight) */
			self->fRight = self->fI;
		} else if (self->fI - self->fLeft > self->fRight - self->fJ) {
			if (self->fI - self->fLeft > 1) {
				top = &self->fStack[self->fDepth];
				top->fLeft = self->fLeft;
				top->fRight = self->fI;
				top->fDivide = self->fDivide;
				self->fDepth++;
				SLIM_ASSERT(self->fDepth <= JS_QUICKSORT_MAX_STACK_DEPTH);
			}
			self->fLeft = self->fJ;
		} else {
			if (self->fRight - self->fJ > 1) {
				top = &self->fStack[self->fDepth];
				top->fLeft = self->fJ;
				top->fRight = self->fRight;
				top->fDivide = self->fDivide;
				self->fDepth++;
				SLIM_ASSERT(self->fDepth <= JS_QUICKSORT_MAX_STACK_DEPTH);
			}
			self->fRight = self->fI;
		}
		TJSSortItem_MakeEmpty(&self->fItemI);
		TJSSortItem_MakeEmpty(&self->fItemJ);
		TJSSortItem_MakeEmpty(&self->fItemPivot);
	}
exit:
	self->fSortState = JS_QUICKSORT_STATE_DONE;
	return SLIM_E_OK;
}

/* TJSSortContext */

enum {
	JS_SORT_STATE_INIT,
	JS_SORT_STATE_SORT,
	JS_SORT_STATE_RETURN,
	JS_SORT_STATES
};

struct TJSSortContext_ {
	slim_int fState;
	TJSQuickSortContext fQuickSortContext;
};
typedef struct TJSSortContext_ TJSSortContext;

static void
TJSSortContext_Initialize(TJSSortContext *self)
{
	slim_memset(self, 0, sizeof(TJSSortContext));
	TJSQuickSortContext_Initialize(&self->fQuickSortContext);
}

static void
TJSSortContext_Finalize(TJSSortContext *self)
{
	TJSQuickSortContext_Finalize(&self->fQuickSortContext);
}

static void
JSSortContext_NotifyDelete(TJSThread in_thrd, slim_opaque *in_userdata)
{
	slim_handle handle = (slim_handle)in_userdata[0];
	TJSSortContext *sortcontext;

	SLIM_ASSERT(handle != slim_nil);
	sortcontext = slim_handle_lock(handle);
	TJSSortContext_Finalize(sortcontext);
	slim_handle_unlock(handle);
	slim_handle_free(handle);
}

/* generic */
void
TJSArrayPrototype_sort(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_handle handle;
	TJSObject fobj;
	TJSSortContext *sortcontext;
	slim_int limit_time, err;
	TJSValue value;

	handle = (slim_handle)TJSThread_FrameUserData(in_thrd, 0);
	if (handle == slim_nil) {
		handle = slim_handle_alloc(sizeof(TJSSortContext));
		if (handle == slim_nil) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		sortcontext = slim_handle_lock(handle);
		TJSSortContext_Initialize(sortcontext);
		slim_handle_unlock(handle);
		TJSThread_SetFrameUserData(in_thrd, 0, (slim_opaque)handle);
		TJSThread_SetFrameUserDataDeleteProc(in_thrd, JSSortContext_NotifyDelete);
	}
	limit_time = TJSThread_ProgressLimitTime(in_thrd);
	sortcontext = slim_handle_lock(handle);
	do {
		switch (sortcontext->fState) {
		case JS_SORT_STATE_INIT:
			if (!TJSRegArray_SetLength(in_reg, 2)) {
				slim_handle_unlock(handle);
				TJSThread_SetMemoryError(in_thrd);
				return;
			}
			TJSRegArray_GetItem(in_reg, 0, &value);
			fobj = TJSValue_FObj(&value);
			if (!TJSValue_IsUndefined(&value) && fobj == js_obj_nil) {
				slim_handle_unlock(handle);
				TJSThread_SetTypeError_Function(in_thrd, slim_nil, &value);
				return;
			}
			TJSQuickSortContext_Start(&sortcontext->fQuickSortContext, in_thrd, in_this, fobj);
			sortcontext->fState = JS_SORT_STATE_SORT;
			/* fall through */
		case JS_SORT_STATE_SORT:
			err = TJSQuickSortContext_Sort(&sortcontext->fQuickSortContext, in_thrd, in_this, in_reg);
			if (err == SLIM_E_WOULDBLOCK) {
				break;
			} else if (err != SLIM_E_OK) {
				slim_handle_unlock(handle);
				return;
			} 
			sortcontext->fState = JS_SORT_STATE_RETURN;
			/* fall through */
		case JS_SORT_STATE_RETURN:
			slim_handle_unlock(handle);
			TJSThread_ReturnSetObj(in_thrd, in_this);
			return;
		}
	} while (limit_time - slimGetTickCount() > 0);
	slim_handle_unlock(handle);
	TJSThread_WouldBlock(in_thrd);
}

void
TJSArrayPrototype_splice(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_word st, delc, n, len;
	slim_int addc;
	TJSObject obj, context_object;
	TJSValue v0, v1;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (TJSRegArray_Length(in_reg) == 0) {
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v0))
		return;
	TJSValue_SetInt(&v1, JS_INT_MAX);
	if (!TJSRegArray_ToNumberDefault(in_thrd, in_reg, 1, &v1))
		return;

	len = TJSArrayObject_GetLength(in_thrd, in_this);
	TJSValue_ToInteger(&v0, TJSThread_Context(in_thrd), &v0);
	st = TJSValue_NormalizeIndex(&v0, len);
	TJSValue_ToInteger(&v1, TJSThread_Context(in_thrd), &v1);
	delc = TJSValue_NormalizeLength(&v1, len - st);
	addc = SLIM_MAX(TJSRegArray_Length(in_reg) - 2, 0);

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	obj = JSArrayObject_New(in_thrd, context_object, JS_OBJ_GCLOCK);
	if (!obj)
		return;
	
	/* slice [st], ..., [st + delc - 1] of in_this and add them to obj */
	if (!TJSArrayObject_ConcatItems(in_thrd, obj, 0, in_this, st, st + delc))
		goto memory_error;
	if (!TJSObject_InvokePutLength(in_thrd, obj, delc))
		goto memory_error;

	/* shift */
	if (delc != addc) {
		if (!TJSArrayObject_ConcatPrototype(in_thrd, in_this, st + delc, len))
			goto memory_error;
		if (!TJSArrayObject_ReverseItems(in_thrd, in_this, st + delc, len))
			goto memory_error;
		if (addc > delc) {	/* right shift */
			if (!TJSArrayObject_ReverseItems(in_thrd, in_this, st + delc, len + addc - delc))
				goto memory_error;
		} else { /* left shift */
			for(n = st + addc; n < st + delc; n++)
				TJSObject_InvokeDeleteIndex(in_thrd, in_this, n);
			if (!TJSArrayObject_ReverseItems(in_thrd, in_this, st + addc, len))
				goto memory_error;
		}
		if (!TJSArrayObject_MaskPrototype(in_thrd, in_this, st + addc, len + addc - delc))
			goto memory_error;
	}

	if (addc > 0) {
		if (!TJSArrayObject_ConcatReg(in_thrd, in_this, st, in_reg, 2, 2 + addc))
			goto memory_error;
	}
	if (!TJSObject_InvokePutLength(in_thrd, in_this, len - delc + addc))
		goto memory_error;
	TJSThread_ReturnSetObj(in_thrd, obj);
memory_error:
	TJSObject_GCUnlock(classe, obj);
}

/*
	unshift is a generic function. 
	Time ... O(n ^ 2).
		n is the number of this object's elements. 
		l is this.length
*/

void
TJSArrayPrototype_unshift(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	slim_int argc;
	slim_word len;
	TJSValue v;

	argc = TJSRegArray_Length(in_reg);
	len = TJSArrayObject_GetLength(in_thrd, in_this);
	if (argc > 0) {
		if (!TJSArrayObject_ConcatPrototype(in_thrd, in_this, 0, len))
			return;
		if (!TJSArrayObject_ReverseItems(in_thrd, in_this, 0, len))
			return;
		if (!TJSArrayObject_ReverseItems(in_thrd, in_this, 0, len + argc))
			return;
		if (!TJSArrayObject_MaskPrototype(in_thrd, in_this, argc, len + argc))
			return;
		if (!TJSArrayObject_ConcatReg(in_thrd, in_this, 0, in_reg, 0, argc))
			return;
		len += argc;
	}
	TJSObject_InvokePutLength(in_thrd, in_this, len);
	TJSValue_SetLength(&v, len, TJSThread_Context(in_thrd));
	TJSThread_ReturnSet(in_thrd, &v);
}

#ifdef SLIM_CONFIG_USE_HBBTV
void 
TJSArrayPrototype_indexOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int pos, len;
	TJSValue v1, v2;
	TFixedString fs;

	TJSRegArray_GetItem(in_reg, 0, &v1);
	if (TJSValue_IsUndefined(&v1)) {
		TJSThread_ReturnSetInt(in_thrd, -1);
		return;
	}
	TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v2);
	TJSValue_ClipInt32(&v2, &pos);
	len = TJSArrayObject_GetLength(in_thrd, in_this);
	if (pos < 0) {
		pos = SLIM_MAX(0, len + pos);
	}

	for ( ; pos < len; pos++) {
		fs = FixedString_NewUint(pos);
		if (fs == slim_nil) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		TJSObject_Get(in_thrd, in_this, fs, JS_OBJECTGET_FLAG_NONE, &v2);
		TFixedString_Delete(fs);
		if (TJSValue_strictEqual(&v1, &v2, slim_nil)) {
			TJSThread_ReturnSetInt(in_thrd, pos);
			return;
		}
	}

	TJSThread_ReturnSetInt(in_thrd, -1);
}
#endif /* SLIM_CONFIG_USE_HBBTV */

TJSObject
JSArrayPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject obj, object_prototype;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	obj = JSObject_New(in_thrd, in_state);
	if (!obj)
		return obj;
	TJSObject_SetClass(classe, obj, classe->fJSArrayObjectClass);
	TJSObject_SetPrototype(classe, obj, object_prototype);
	/* array.length */
	TJSValue_SetLength(&v, 0, TJSThread_Context(in_thrd));
	if (!TJSObject_Put(in_thrd, obj, classe->fFS_length, &v, JS_A_DONTENUM | JS_A_DONTDELETE)) {
		TJSObject_GCUnlock(classe, obj);
		return js_obj_nil;
	}

	/* array.methods */
	if (!TJSObject_PutDelayCCodeObj(in_thrd, obj, in_context_object, classe->fJSArrayPrototype_BindDelayCCodeObj,
			classe->fJSArrayPrototype_Size_BindDelayCCodeObj)) {
		TJSObject_GCUnlock(classe, obj);
		return js_obj_nil;
	}
	return obj;
}

slim_bool
JSArrayConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_Array);
}

#ifdef SLIM_CONFIG_USE_WIDGET
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
static slim_bool
TJSArrayObject_ConcatValue(TJSThread in_thrd, TJSObject in_obj, slim_word in_len,
						 TJSValue *in_value, slim_int in_value_len)
{
	slim_int i;

	for(i = 0; i < in_value_len; i++) {
		if (!TJSObject_InvokePutIndex(in_thrd, in_obj, in_len++, &in_value[i]))
			return slim_false;
	}

	return slim_true;
}

/* see TJSArrayPrototype_splice */
slim_int
TJSArrayPrototype_widget_splice(TJSThread in_thrd, TJSObject in_this, slim_int in_st, slim_int in_en,
								TJSValue *in_value, slim_int in_len)
{
	slim_word st, delc, n, len;
	slim_int addc;
	TJSValue v0, v1;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (in_len < 0) {
		return SLIM_E_GENERIC;
	}

	len = TJSArrayObject_GetLength(in_thrd, in_this);
	TJSValue_SetInt(&v0, in_st);
	st = TJSValue_NormalizeIndex(&v0, len);
	TJSValue_SetInt(&v1, in_en);
	delc = TJSValue_NormalizeLength(&v1, len - st);
	addc = in_len;

	/* shift */
	if (delc != addc) {
		if (!TJSArrayObject_ConcatPrototype(in_thrd, in_this, st + delc, len)) {
			goto memory_error;
		}
		if (!TJSArrayObject_ReverseItems(in_thrd, in_this, st + delc, len)) {
			goto memory_error;
		}
		if (addc > delc) {	/* right shift */
			if (!TJSArrayObject_ReverseItems(in_thrd, in_this, st + delc, len + addc - delc)) {
				goto memory_error;
			}
		} else { /* left shift */
			for(n = st + addc; n < st + delc; n++) {
				TJSObject_InvokeDeleteIndex(in_thrd, in_this, n);
			}
			if (!TJSArrayObject_ReverseItems(in_thrd, in_this, st + addc, len)) {
				goto memory_error;
			}
		}
		if (!TJSArrayObject_MaskPrototype(in_thrd, in_this, st + addc, len + addc - delc)) {
			goto memory_error;
		}
	}

	if (addc > 0) {
		if (!TJSArrayObject_ConcatValue(in_thrd, in_this, st, in_value, in_len)) {
			goto memory_error;
		}
	}
	if (!TJSObject_InvokePutLength(in_thrd, in_this, len - delc + addc)) {
		goto memory_error;
	}

	return SLIM_E_OK;

memory_error:
	return SLIM_E_NOMEM;
}
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
#endif /* SLIM_CONFIG_USE_WIDGET */

#endif /* end !SLIM_CONFIG_LOOM */
