/*
	jsfunc.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* Arguments Object */

slim_char *
TJSArgumentsObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Object;
}

/*
	arguments[0] => the 0th formal argument,
	arguments[1] => the 1st formal argument, ...
*/

slim_bool
TJSArgumentsObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	slim_bool b;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	b = TJSObject_Get(in_thrd, in_obj, in_prop, JS_OBJECTGET_FLAG_NONE, out_v);
	if (!TJSValue_IsLID(out_v))
		return b;
	TJSObject_Value(classe, in_obj, &v);
	SLIM_ASSERT(TJSValue_IsObj(&v));
	return TJSObject_InvokeGet(in_thrd, TJSValue_Obj(&v),
		TJSValue_LID(out_v), JS_OBJECTGET_FLAG_NONE, out_v);
}

slim_bool
TJSArgumentsObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	TJSObject_Get(in_thrd, in_obj, in_prop, JS_OBJECTGET_FLAG_NONE, &v);
	if (!TJSValue_IsLID(&v))
		return TJSObject_Put(in_thrd, in_obj, in_prop, in_v, in_attr);

	in_prop = TJSValue_LID(&v);
	TJSObject_Value(classe, in_obj, &v);
	SLIM_ASSERT(TJSValue_IsObj(&v));
	in_obj = TJSValue_Obj(&v);
	return TJSObject_InvokePut(in_thrd, in_obj, in_prop, in_v);
}

void
TJSArgumentsObject_GCMark(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;

	iself = TJSObject_Locate(in_class, self);
	SLIM_ASSERT(TJSValue_IsObj(&iself->fValue));
	TJSObject_SetGCGray(in_class, TJSValue_Obj(&iself->fValue));
	TJSObject_Unlocate(in_class, self);
}

slim_bool
JSArgumentsConstructor_Instanceof(TJSClass *in_class, TJSObject self)
{
	return (TJSObject_Class(in_class, self) == in_class->fJSArgumentsObjectClass);
}

static TJSObject
JSArgumentsObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSRegArray *in_arg,
					  TJSObject in_function, TJSObject in_local, TJSIDList *in_formal_id)
{
	TJSObject self, internal_prototype;
	TJSValue v;
	slim_char buf[11];
	slim_int i, argc, offset, l, len;
	slim_pix pix;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	internal_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (!self)
		return slim_nil;
	TJSObject_SetClass(classe, self, classe->fJSArgumentsObjectClass);
	TJSObject_SetPrototype(classe, self, internal_prototype);
	TJSValue_SetObj(&v, classe, in_local);
	TJSObject_SetValue(classe, self, &v);

	argc = TJSRegArray_Argc(in_arg);

	TJSValue_SetInt(&v, argc);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_length, &v, JS_A_DONTENUM))
		goto memory_error;

	TJSValue_SetObj(&v, classe, in_function);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_callee, &v, JS_A_DONTENUM))
		goto memory_error;

	if (argc > 0) {
		len = TJSIDList_Length(in_formal_id);
		len = SLIM_MIN(argc, len);
		pix = TJSIDList_First(in_formal_id);
		for (i = 0; i < len; i++) {
			/* arguments[i] is alias of local object's i-th arg */
			TJSValue_SetLID(&v, TJSIDList_GetItem(in_formal_id, pix));
			l = slim_format_int(buf, i);
			if (!TJSObject_PutSS(in_thrd, self, buf, l, &v, JS_A_DONTENUM))
				goto memory_error;
			pix = TJSIDList_Next(in_formal_id, pix);
		}

		offset = TJSRegArray_Length(in_arg) - argc;
		SLIM_ASSERT(offset >= 0);
		for(; i < argc; i++) {
			l = slim_format_int(buf, i);
			TJSRegArray_GetItem(in_arg, i + offset, &v);
			if (!TJSObject_PutSS(in_thrd, self, buf, l, &v, JS_A_DONTENUM))
				goto memory_error;
		}
	}
	return self;
memory_error:
	TJSObject_GCUnlock(classe, self);
	return slim_nil;
}

slim_bool
JSDelayArgumentsObject_New(TJSThread in_thrd, TJSObject in_base_obj, TFixedString in_id,
				  TJSDelayObjectBase *in_delay_obj, TJSValue *out_v)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSValue value;
	slim_int depth;
	TJSObject arg_obj, func_obj, context_object;
	TJSFunction func;
	TJSFrameArray *stack;
	TJSFrame *frame;
	SLIM_ASSERT(TJSValue_IsDelayObj(out_v));
	context_object = out_v->uDelayObject.fContextObject;

	SLIM_ASSERT(JSLocalConstructor_Instanceof(classe, in_base_obj));
	TJSObject_Value(classe, in_base_obj, &value);
	SLIM_ASSERT(TJSValue_IsUserData(&value));
	depth = (slim_int)TJSValue_UserData(&value);

	stack = TJSThread_LockStack(in_thrd);
	if (TJSFrameArray_Length(stack) > depth) {
		frame = TJSFrameArray_LocateItem(stack, depth);
		func_obj = frame->fFObj;
		TJSFrameArray_UnlocateItem(stack, depth);
	} else {
		SLIM_ASSERT(TJSFrameArray_Length(stack) == depth);
		frame = TJSThread_LockFrame(in_thrd);
		func_obj = frame->fFObj;
		TJSThread_UnlockFrame(in_thrd);
	}
	func = TJSFunctionObject_TJSFunction(classe, func_obj);

	frame = TJSFrameArray_LockItem(stack, depth - 1);
	arg_obj = JSArgumentsObject_New(in_thrd, context_object, JS_OBJ_GCLOCK, &frame->fReg, func_obj,
		in_base_obj, TJSFunction_ArgLock(func));
	TJSFunction_ArgUnlock(func);
	TJSFrameArray_UnlockItem(stack, depth - 1);
	TJSThread_UnlockStack(in_thrd);

	if (!arg_obj)
		return slim_false;
	/* base[id] = arg_obj */
	TJSValue_SetObj(out_v, classe, arg_obj);
	if (!TJSObject_InvokePutX(in_thrd, in_base_obj, in_id, out_v, JS_A_NORMAL)) {
		TJSValue_SetUndefined(out_v);
		TJSObject_GCUnlock(classe, arg_obj);
		return slim_false;
	}
	TJSObject_GCUnlock(classe, arg_obj);
	return slim_true;
}

/* */

#define JSBINDHASH_TABLESIZE_THRESHOLD (31)
#define JSBINDHASH_TABLESIZEMASK (8)
#define JS_FIXEDSTRING_HASH(fs) ((slim_int)(fs) >> 2)

struct iTJSBindHash_ {
	slim_int fTableSize; /* # of allocated iTJSBind */
	slim_int fUsedSize;
	iTJSBind fHashTable[1]; /* variable length */
};
typedef struct iTJSBindHash_ iTJSBindHash;

#ifdef SLIM_CONFIG_DEBUG
static slim_vhandle
TJSBINDHASH_CASTTO_VHANDLE(TJSBindHash self)
{
	return (slim_vhandle)self;
}
#else
#define TJSBINDHASH_CASTTO_VHANDLE(self) ((slim_vhandle)self)
#endif

#define TJSBindHash_Lock(self) ((iTJSBindHash*)slim_vhandle_lock(TJSBINDHASH_CASTTO_VHANDLE(self)))
#define TJSBindHash_Unlock(self) (slim_vhandle_unlock(TJSBINDHASH_CASTTO_VHANDLE(self)))
#define TJSBindHash_Locate(self) ((iTJSBindHash*)slim_vhandle_locate(TJSBINDHASH_CASTTO_VHANDLE(self)))
#define TJSBindHash_Unlocate(self) (slim_vhandle_unlocate(TJSBINDHASH_CASTTO_VHANDLE(self)))


#define TJSBINDHASH_FIRSTITEM(self, prop) (&(self)->fHashTable[JS_FIXEDSTRING_HASH(prop) & (JSBINDHASH_TABLESIZEMASK - 1)])

static slim_int
JSBindHash_Sizeof(slim_int in_table_size)
{
	SLIM_ASSERT(in_table_size >= JSBINDHASH_TABLESIZEMASK);
	return SLIM_OFFSETOF(iTJSBindHash, fHashTable[0]) + sizeof(iTJSBind) * in_table_size;
}

typedef struct hashTable_ {
	slim_byte fByte[sizeof(iTJSBind) * JSBINDHASH_TABLESIZEMASK];
} hashTable;
static const hashTable emptyTable = {0};

static void
iTJSBindHash_Initialize(iTJSBindHash *self, slim_int in_table_size)
{
	self->fTableSize = in_table_size;
	self->fUsedSize = JSBINDHASH_TABLESIZEMASK;
	*((hashTable*)&self->fHashTable[0]) = emptyTable;
}

static void
iTJSBindHash_Finalize(iTJSBindHash *self)
{
	slim_int i;
	iTJSBind *ibind;

	for(i = 0; i < self->fUsedSize; i++) {
		ibind = &self->fHashTable[i];
		if (ibind->fID) { /* check used */
			TFixedString_Delete(ibind->fID);
			TJSValue_Delete(&ibind->fValue);
		}
	}
	self->fUsedSize = 0;
}

static iTJSBind *
iTJSBindHash_Find(iTJSBindHash *self, TFixedString in_prop, slim_int *out_prev_index)
{
	iTJSBind *item;
	slim_int next_index;

	SLIM_ASSERT(self->fUsedSize >= JSBINDHASH_TABLESIZEMASK);

	item = TJSBINDHASH_FIRSTITEM(self, in_prop);
	if (item->fID) {
		for(;;) {
			if (TFixedString_EqualFS(item->fID, in_prop))
				return item;
			next_index = (slim_int)item->fHashNext;
			if (next_index <= 0)
				break;
			item = &self->fHashTable[next_index];
		}
	}
	if (out_prev_index)
		*out_prev_index = item - &self->fHashTable[0];
	return slim_nil;
}

static iTJSBind *
iTJSBindHash_Insert(iTJSBindHash *self, iTJSBind *in_prev_item)
{
	slim_int index;
	iTJSBind *item;

	if (!in_prev_item->fID)
		return in_prev_item;
	SLIM_ASSERT(self->fUsedSize < self->fTableSize);
	index = self->fUsedSize++;
	in_prev_item->fHashNext = (slim_opaque)index;
	item = &self->fHashTable[index];
	return item;
}

TJSBindHash
JSBindHash_New(slim_int in_num_of_variables)
{
	TJSBindHash self;
	iTJSBindHash *iself;
	slim_int table_size;

	table_size = in_num_of_variables + JSBINDHASH_TABLESIZEMASK;
	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	self = (TJSBindHash)slim_vhandle_alloc(JSBindHash_Sizeof(table_size));
	SLIM_FROM_POP();
	if (!self)
		return slim_nil;
	iself = TJSBindHash_Locate(self);
	iTJSBindHash_Initialize(iself, table_size);
	TJSBindHash_Unlocate(self);
	return self;
}

void
TJSBindHash_Delete(TJSBindHash self)
{
	iTJSBindHash *iself;

	iself = TJSBindHash_Locate(self);
	iTJSBindHash_Finalize(iself);
	TJSBindHash_Unlocate(self);
	slim_vhandle_free((slim_vhandle)self);
}

slim_int
TJSBindHash_InsertProperty(TJSBindHash self, TFixedString in_prop)
{
	iTJSBindHash *ihash;
	iTJSBind *ibind;
	slim_int index, prev_index;

	ihash = TJSBindHash_Lock(self);
	ibind = iTJSBindHash_Find(ihash, in_prop, &prev_index);
	if (!ibind) {
		ibind = iTJSBindHash_Insert(ihash, &ihash->fHashTable[prev_index]);
		ibind->fID = FixedString_NewFS(in_prop);
		ibind->fAttribute = JS_A_DONTDELETE;
		TJSValue_SetUndefined(&ibind->fValue);
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
		ibind->fHash = (slim_int)(0 ^ TFixedString_Hash(in_prop));
#endif
		ibind->fHashNext = (slim_opaque)0;
		ibind->fObject = slim_nil;
	}
	index = (slim_byte*)&ibind->fValue - (slim_byte*)ihash;
	TJSBindHash_Unlock(self);
	return index;
}

slim_int
TJSBindHash_IndexOfProperty(TJSBindHash self, TFixedString in_prop)
{
	iTJSBindHash *ihash;
	iTJSBind *ibind;
	slim_int index;

	ihash = TJSBindHash_Locate(self);
	ibind = iTJSBindHash_Find(ihash, in_prop, slim_nil);
	if (ibind) {
		SLIM_ASSERT(TFixedString_EqualFS(in_prop, ibind->fID));
		index = (slim_byte*)&ibind->fValue - (slim_byte*)ihash;
	}else{
		index = -1;
	}
	TJSBindHash_Unlocate(self);
	return index;
}

static slim_bool
TJSBindHash_Recycle(TJSBindHash self, slim_int in_num_of_variables)
{
	iTJSBindHash *iself;
	slim_int table_size, old_table_size;

	table_size = in_num_of_variables + JSBINDHASH_TABLESIZEMASK;
	if (table_size < JSBINDHASH_TABLESIZE_THRESHOLD)
		table_size = JSBINDHASH_TABLESIZE_THRESHOLD;
	iself = TJSBindHash_Locate(self);
	old_table_size = iself->fTableSize;
	iTJSBindHash_Finalize(iself);
	if (table_size > old_table_size) {
		TJSBindHash_Unlocate(self);
		if (!slim_vhandle_realloc((slim_vhandle)self, JSBindHash_Sizeof(table_size)))
			return slim_false;
		iself = TJSBindHash_Locate(self);
	} else {
		table_size = old_table_size;
	}
	iTJSBindHash_Initialize(iself, table_size);
	TJSBindHash_Unlocate(self);
	return slim_true;
}

static slim_bool
TJSBindHash_Extend(TJSBindHash self)
{
	iTJSBindHash *iself;
	slim_int table_size;

	iself = TJSBindHash_Locate(self);
	SLIM_ASSERT(iself->fUsedSize == iself->fTableSize);
	table_size = iself->fTableSize + JSBINDHASH_TABLESIZE_THRESHOLD;
	TJSBindHash_Unlocate(self);
	if (!slim_vhandle_realloc((slim_vhandle)self, JSBindHash_Sizeof(table_size)))
		return slim_false;
	iself = TJSBindHash_Locate(self);
	iself->fTableSize = table_size;
	TJSBindHash_Unlocate(self);
	return slim_true;
}

/* LocalObject(Activation Object in ECMAScript 3) */

slim_char *
TJSLocalObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Activation");
}

slim_bool
JSLocalConstructor_Instanceof(TJSClass *in_classe, TJSObject in_obj)
{
	return (TJSObject_Class(in_classe, in_obj)->fID == SLIM_OBJCLASS_JS_LOCAL);
}

slim_bool
TJSObject_CheckUseHash(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj)->fGet == TJSHashObject_Get);
}

#define iTJSHashObject_BindHash(iobj) (SLIM_ASSERT(TJSValue_IsUserData(&iobj->fValue)), ((TJSBindHash)TJSValue_UserData2(&iobj->fValue)))

TJSBindHash
TJSHashObject_BindHash(TJSClass *in_class, TJSObject in_obj)
{
	iTJSObject *iobj;
	TJSBindHash hash;

	iobj = TJSObject_Locate(in_class, in_obj);
	hash = iTJSHashObject_BindHash(iobj);
	TJSObject_Unlocate(in_class, in_obj);
	return hash;
}

slim_bool
TJSHashObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;
	TJSBindHash hash;
	iTJSBindHash *ihash;
	iTJSBind *ibind;

	iobj = TJSObject_Locate(classe, in_obj);
	hash = iTJSHashObject_BindHash(iobj);
	TJSObject_Unlocate(classe, in_obj);
	ihash = TJSBindHash_Locate(hash);
	ibind = iTJSBindHash_Find(ihash, in_prop, slim_nil);
	if (ibind && !iTJSBind_IsDeleted(ibind)) {
		TJSValue_ShallowCopy(out_v, &ibind->fValue);
		TJSBindHash_Unlocate(hash);
		SLIM_ASSERT(!(TJSValue_IsGetterSetter(out_v)));
		if (TJSValue_IsDelayObj(out_v)) {
			TJSObject_InvokeNewDelayObject(in_thrd, in_obj, in_prop, TJSValue_DelayObj(out_v), out_v);
		}
		return slim_true;
	} else {
		TJSValue_SetUndefined(out_v); /* for safety */
		TJSBindHash_Unlocate(hash);
		return slim_false;
	}
}

slim_bool
TJSHashObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;
	TJSBindHash hash;
	iTJSBindHash *ihash;
	iTJSBind *ibind;
	slim_int prev_index;
	TJSValue tmp;
	TFixedString fs;

	if (TJSValue_IsObj(in_v))
		TJSObject_WriteBarrier(TJSThread_JSClass(in_thrd), in_obj, TJSValue_Obj(in_v));

	iobj = TJSObject_Locate(classe, in_obj);
	hash = iTJSHashObject_BindHash(iobj);
	TJSObject_Unlocate(classe, in_obj);
	ihash = TJSBindHash_Locate(hash);
	ibind = iTJSBindHash_Find(ihash, in_prop, &prev_index);
	if (ibind) {
		if (iTJSBind_IsDeleted(ibind)) {
			ibind->fAttribute = in_attr;
			TJSValue_Use(in_v, &ibind->fValue);
		} else {
			TJSValue_Use(in_v, &tmp);
			TJSValue_Delete(&ibind->fValue);
			TJSValue_ShallowCopy(&ibind->fValue, &tmp);
		}
		TJSBindHash_Unlocate(hash);
		return slim_true;
	}
	if (ihash->fUsedSize >= ihash->fTableSize) {
		TJSBindHash_Unlocate(hash);
		if (!TJSBindHash_Extend(hash)) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_false;
		}
	} else {
		TJSBindHash_Unlocate(hash);
	}

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_prop != slim_nil);
#endif
	fs = FixedString_NewFS(in_prop);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!fs) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}
#endif
	ihash = TJSBindHash_Locate(hash);
	ibind = iTJSBindHash_Insert(ihash, &ihash->fHashTable[prev_index]);
	ibind->fHashNext = (slim_opaque)0;
	ibind->fObject = slim_nil;
	ibind->fID = fs;
	ibind->fAttribute = in_attr;
	TJSValue_Use(in_v, &ibind->fValue);
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	ibind->fHash = (slim_int)(0 ^ TFixedString_Hash(fs));
#endif
	TJSBindHash_Unlocate(hash);
	return slim_true;
}

slim_int
TJSHashObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
#ifdef SLIM_CONFIG_DEBUG
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;

	iobj = TJSObject_Locate(classe, in_obj);
	SLIM_ASSERT(iobj->fPrototype == slim_nil);
	TJSObject_Unlocate(classe, in_obj);
#endif
	/* All properties of activation objects are writable */
	out_canput->fAttrFlag = JS_A_NORMAL;
	return SLIM_E_OK;
}

slim_bool
TJSHashObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;
	TJSBindHash hash;
	iTJSBindHash *ihash;
	iTJSBind *ibind;
	slim_bool found;

	iobj = TJSObject_Locate(classe, in_obj);
	hash = iTJSHashObject_BindHash(iobj);
	TJSObject_Unlocate(classe, in_obj);
	ihash = TJSBindHash_Locate(hash);
	ibind = iTJSBindHash_Find(ihash, in_prop, slim_nil);
	found = (ibind && !iTJSBind_IsDeleted(ibind));
	TJSBindHash_Unlocate(hash);
	return found;
}

slim_int
TJSHashObject_ApplyOperator(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;
	TJSBindHash hash;
	iTJSBindHash *ihash;
	iTJSBind *ibind;
	slim_int err;

	iobj = TJSObject_Locate(classe, in_obj);
	hash = iTJSHashObject_BindHash(iobj);
	TJSObject_Unlocate(classe, in_obj);
	ihash = TJSBindHash_Locate(hash);
	ibind = iTJSBindHash_Find(ihash, in_prop, slim_nil);
	if (ibind && !iTJSBind_IsDeleted(ibind)) {
		if (!TJSValue_IsDelayObj(&ibind->fValue)) {
			err = (*in_proc)(&ibind->fValue, ibind->fAttribute, in_userdata, out_value);
			TJSBindHash_Unlocate(hash);
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
			return err;
		}
		TJSBindHash_Unlocate(hash);
		return SLIM_E_NOTSUPPORTED;
	} else {
		TJSBindHash_Unlocate(hash);
		return SLIM_E_NOTFOUND;
	}
}

TJSDirectAccessor
TJSHashObject_PeekDirectAccessor(TJSClass *in_class, TJSObject in_obj)
{
	iTJSObject *iobj;
	TJSBindHash hash;

	iobj = TJSObject_Locate(in_class, in_obj);
	hash = iTJSHashObject_BindHash(iobj);
	TJSObject_Unlocate(in_class, in_obj);
	return (TJSDirectAccessor)hash;
}

slim_bool
TJSHashObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop)
{
	return slim_false;
}

slim_int
TJSHashObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	SLIM_ASSERT(slim_false);
	return SLIM_E_NOTFOUND;
}

slim_int
TJSHashObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	SLIM_ASSERT(slim_false);
	return SLIM_E_NOTFOUND;
}

void
TJSHashObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
	TJSBindHash hash;

	hash = TJSHashObject_BindHash(in_class, in_obj);
	TJSBindHash_Delete(hash);
}

void
TJSHashObject_GCMark(TJSClass *in_class, TJSObject in_obj)
{
	TJSBindHash hash;
	iTJSBindHash *ihash;
	slim_int i;
	iTJSBind *ibind;

	hash = TJSHashObject_BindHash(in_class, in_obj);
	ihash = TJSBindHash_Locate(hash);
	for(i = 0; i < ihash->fUsedSize; i++) {
		ibind = &ihash->fHashTable[i];
		if (ibind->fID && !iTJSBind_IsDeleted(ibind) && TJSValue_IsObj(&ibind->fValue)) {
			TJSObject_SetGCGray(in_class, TJSValue_Obj(&ibind->fValue));
		}
	}
	TJSBindHash_Unlocate(hash);
}

static TJSObject
JSLocalHashObject_New(TJSThread in_thrd, TJSFunction in_tfunc)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSFrameArray *stack;
	slim_int depth, num_of_variables;
	TJSObject obj;
	iTJSObject *iobj;
	TJSBindHash hash;

	stack = TJSThread_LockStack(in_thrd);
	depth = TJSFrameArray_Length(stack) + 1;
	TJSThread_UnlockStack(in_thrd);

	num_of_variables = TJSFunction_NumOfVariables(in_tfunc);

	obj = TJSThread_ObjectPoolGetHash(in_thrd);
	if (obj) {
		iobj = TJSObject_Locate(classe, obj);
		SLIM_ASSERT(iobj->fClass == classe->fJSLocalHashObjectClass);
		SLIM_ASSERT(TJSValue_IsUserData(&iobj->fValue));
		iobj->fValue.uUserData.fUserData = (slim_opaque)depth;
		hash = (TJSBindHash)iobj->fValue.uUserData.fUserData2;
		TJSObject_Unlocate(classe, obj);

		if (!TJSBindHash_Recycle(hash, num_of_variables)) {
			TJSThread_SetMemoryError(in_thrd);
			TJSObject_GCUnlock(classe, obj);
			return slim_false;
		}
	} else {
		hash = JSBindHash_New(num_of_variables);
		if (!hash) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_nil;
		}
		obj = JSObject_New(in_thrd, JS_OBJ_GCLOCK);
		if (!obj) {
			TJSBindHash_Delete(hash);
			return obj;
		}
		iobj = TJSObject_Locate(classe, obj);
		iobj->fClass = classe->fJSLocalHashObjectClass;
		iobj->fPrototype = slim_nil;
		iobj->fValue.uUserData.fType = JS_PRM_USERDATA;
		iobj->fValue.uUserData.fUserData = (slim_opaque)depth;
		iobj->fValue.uUserData.fUserData2 = (slim_opaque)hash;
		iobj->fObjectFlag |= SLIM_JSOBJECT_FLAG_TEMPORARY;
		TJSObject_Unlocate(classe, obj);
	}
	return obj;
}

/*
	in_arg		actual arguments
	ifunc->fArg	formal arguments
 */

static TJSObject
JSLocalObject_New(TJSThread in_thrd, TJSObject in_context_object, TJSRegArray *in_arg, TJSFunction in_tfunc)
{
	TJSObject obj;
	slim_int i, argc, len, depth;
	TJSIDList *id_array;
	TJSValue v;
	slim_pix pix;
	TJSClass *classe;
	TJSFrameArray *stack;
	slim_bool ok;
	iTJSObject *iobj;

	classe = TJSThread_JSClass(in_thrd);

	if (TJSFunction_Flag(in_tfunc) & JS_FUNCTION_FLAG_DONTUSEHASH) {
		obj = JSObject_New(in_thrd, JS_OBJ_GCLOCK);
		if (!obj)
			return obj;
		stack = TJSThread_LockStack(in_thrd);
		depth = TJSFrameArray_Length(stack) + 1;
		TJSThread_UnlockStack(in_thrd);
		iobj = TJSObject_Locate(classe, obj);
		iobj->fClass = classe->fJSLocalObjectClass;
		iobj->fPrototype = slim_nil;
		iobj->fValue.uUserData.fType = JS_PRM_USERDATA;
		iobj->fValue.uUserData.fUserData = (slim_opaque)depth;
		iobj->fValue.uUserData.fUserData2 = slim_nil;
		TJSObject_Unlocate(classe, obj);
	} else {
		obj = JSLocalHashObject_New(in_thrd, in_tfunc);
		if (!obj)
			return obj;
	}
	argc = TJSRegArray_Argc(in_arg);
	id_array = TJSFunction_ArgLock(in_tfunc);
	len = TJSIDList_Length(id_array);
	pix = TJSIDList_First(id_array);
	for (i = 0; i < SLIM_MIN(argc, len); i++) {
		TJSRegArray_GetItem(in_arg, TJSRegArray_Length(in_arg) - argc + i, &v);
		if (!TJSObject_InvokePutX(in_thrd, obj, TJSIDList_GetItem(id_array, pix), &v, JS_A_DONTDELETE))
			goto memory_error;
		pix = TJSIDList_Next(id_array, pix);
	}
	TJSValue_SetUndefined(&v);
	for (; i < len; i++) {
		if (!TJSObject_InvokePutX(in_thrd, obj, TJSIDList_GetItem(id_array, pix), &v, JS_A_DONTDELETE))
			goto memory_error;
		pix = TJSIDList_Next(id_array, pix);
	}
	TJSFunction_ArgUnlock(in_tfunc);

	TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)classe->fJSDelayObject_Arguments);
	ok = TJSObject_InvokePutX(in_thrd, obj, classe->fFS_arguments, &v, JS_A_DONTDELETE);
	if (!ok) {
		TJSObject_GCUnlock(classe, obj);
		return slim_nil;
	}
	return obj;

memory_error:
	TJSFunction_ArgUnlock(in_tfunc);
	TJSObject_GCUnlock(classe, obj);
	return slim_nil;
}

slim_bool
TJSObject_InvokeAddVariables(TJSThread in_thrd, TJSObject self, TJSScope in_scope, TJSFunction in_function, TJSObject in_context_object)
{
	TJSFunction tfunc2, *pfunc;
	TJSIDList *id_array;
	TJSFunctionList *f_array;
	TListVisit visit;
	TFixedString id;
	TJSValue v;
	slim_int i, len;
	slim_bool b, has_prop;
	slim_pix pix;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	/* Add local variables */
	id_array = TJSFunction_LocalLock(in_function);
	len = TJSIDList_Length(id_array);
	TJSValue_SetUndefined(&v);
	pix = TJSIDList_First(id_array);
	for (i = 0; i < len; i++) {
		id = TJSIDList_GetItem(id_array, pix);
		SLIM_LOG_FUNCENTER(TJSThread, ClearBreakProgress, in_thrd, (""));
		TJSThread_ClearBreakProgress(in_thrd);
		SLIM_LOG_FUNCEXIT((""));
		has_prop = TJSObject_InvokeHasProperty(in_thrd, self, id, JS_HASPROP_IGNOREHOST);
		if (TJSThread_CheckBreakProgress(in_thrd))
			has_prop = slim_false;
		if (!has_prop) {
			if (!TJSObject_InvokePutX(in_thrd, self, id, &v, JS_A_DONTDELETE)) {
				TJSFunction_LocalUnlock(in_function);
				return slim_false;
			}
		}
		pix = TJSIDList_Next(id_array, pix);
	}
	TJSFunction_LocalUnlock(in_function);

	f_array = TJSFunction_FunctionLock(in_function);
	/* Add functions */
	if (TJSFunctionList_BeginVisit(f_array, slim_pix_nil, &visit)) {
		pfunc = TJSFunctionList_VisitFirst(f_array, &visit);
		while (pfunc) {
			tfunc2 = *pfunc;
			if (TJSFunction_CodeType(tfunc2) != JS_CODETYPE_FUNCTIONDECLARATION ||
				(id = TJSFunction_FuncName(tfunc2)) == slim_nil)
				goto next;
			TJSValue_SetObj(&v, classe, JSFunctionObject_New(in_thrd, in_context_object, JS_OBJ_GCLOCK, tfunc2, in_scope));
			if (!TJSValue_Obj(&v))
				goto memory_error;
			b = TJSObject_InvokePutX(in_thrd, self, id, &v, JS_A_DONTDELETE);
			TJSObject_GCUnlock(classe, TJSValue_Obj(&v));
			if (!b)
				goto memory_error;
next:
			pfunc = TJSFunctionList_VisitNext(f_array, &visit);
		}
		TJSFunctionList_EndVisit(f_array, &visit);
	}
	TJSFunction_FunctionUnlock(in_function);
	return slim_true;

memory_error:
	TJSFunctionList_EndVisit(f_array, &visit);
	TJSFunction_FunctionUnlock(in_function);
	return slim_false;
}

TJSObject
JSObjectObject_NewFObj(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSObject in_function)
{
	TJSObject obj;
	TJSValue v;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	obj = JSObjectObject_New(in_thrd, in_context_object, in_state);
	if (!obj)
		return obj;
	TJSObject_InvokeGet(in_thrd, in_function, classe->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &v);
	if (TJSValue_IsObj(&v))
		TJSObject_SetPrototype(classe, obj, TJSValue_Obj(&v));
	TJSValue_DeleteNTS(&v);
	return obj;
}

/* Function Object */

slim_char *
TJSFunctionObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Function;
}

slim_char *
TJSFunctionObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len)
{
	if (out_len) {
		*out_len = SLIM_TKLEN_JSTOKEN_function;
	}
	return SLIM_TKNAM_JSTOKEN_function;
}

slim_bool
TJSFunctionObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag,
					  TJSValue *out_v)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSFrame *frame;

	/*	JavaScript 1.4: deprecated arguments (of Function Object). */
	if (TFixedString_EqualFS(in_prop, classe->fFS_arguments)) {
		if (TJSThread_IsProgress(in_thrd)) {
			frame = TJSThread_LockFrame(in_thrd);
			SLIM_ASSERT(frame->fFObj);
			if (frame->fFObj != in_obj) {
				TJSThread_UnlockFrame(in_thrd);
				TJSValue_SetNull(out_v);
				return slim_true;
			}
			in_obj = frame->fLocal;
			TJSThread_UnlockFrame(in_thrd);
			return TJSObject_InvokeGetX(in_thrd, in_obj, in_prop, in_flag, out_v);
		}
	}
	return TJSObject_Get(in_thrd, in_obj, in_prop, in_flag, out_v);
}

slim_bool
TJSFunctionObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	if (TFixedString_EqualFS(in_prop, classe->fFS_arguments)) {
		return slim_true;
	} else {
		return TJSObject_HasProperty(in_thrd, in_obj, in_prop, in_attr);
	}
}

void
TJSFunctionObject_Finalize(TJSClass *in_class, TJSObject self)
{
	TJSValue v;

	TJSObject_Value(in_class, self, &v);
	TJSFunction_Delete(TJSValue_Function(&v));
}

/*
	obj.func();
 */

slim_bool
TJSFunctionObject_Call(TJSThread in_thrd, TJSObject in_this, TJSObject self,
					   TJSRegArray *in_arg)
{
	TJSFrame frame;
	TJSRegContainerArray container;
	TJSScope scope;
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TJSDirectAccessor accessor;
	iTJSObject *iobj;
	TJSObject context_object;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&frame, 0, sizeof(TJSFrame));
#endif
	container = TJSThread_RegContainer(in_thrd);
	if (!TJSRegArray_Initialize(&frame.fReg, container, in_arg)) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}

	iobj = TJSObject_Locate(classe, in_this);
	iobj->fObjectFlag &= ~SLIM_JSOBJECT_FLAG_WRAPPER;
	TJSObject_Unlocate(classe, in_this);
	context_object = TJSFunctionObject_ContextObject(classe, self);
	frame.fFObj = self;
	frame.fContextObject = context_object;
	frame.fTJSFunction = TJSFunctionObject_TJSFunction(classe, self);
	frame.fCCode = slim_nil;
	frame.fThis = in_this;
	frame.fPC = 0;
	frame.fInstructionState = JS_INST_STATE_INIT;
	frame.fCount = 0;
	frame.fFrameFlag = SLIM_JSFRAME_FLAG_NONE;
	frame.fFCType = TJSThread_CallType(in_thrd);
	frame.fFC.uCall.fDeleteProc = slim_nil;
	frame.fDebugData = slim_nil;
#ifdef SLIM_CONFIG_JS_DEBUG
	frame.fCurrentOfflen.off = 0;
	frame.fCurrentOfflen.len = 0;
#endif
	SLIM_ASSERT(frame.fFCType == JS_F_CALL || frame.fFCType == JS_F_CONSTRUCT);
	scope = TJSFunctionObject_Scope(classe, self);
	SLIM_ASSERT(scope);

	switch(TJSFunction_CodeType(frame.fTJSFunction)) {
	case JS_CODETYPE_GLOBAL:
	case JS_CODETYPE_PSEUDO_GLOBAL:
		SLIM_ASSERT(frame.fFCType == JS_F_CALL);
		frame.fLocal = in_this;
		TJSObject_GCLock(classe, frame.fLocal);
		frame.fScope = scope;
		TJSScope_Use(scope, 1);
		break;
	case JS_CODETYPE_FUNCTIONDECLARATION:
	case JS_CODETYPE_FUNCTIONEXPRESSION:
		frame.fLocal = JSLocalObject_New(in_thrd, context_object, in_arg, frame.fTJSFunction);
		if (!frame.fLocal)
			goto memory_error1;
		frame.fScope = JSScope_New(frame.fLocal, scope);
		if (!frame.fScope) {
			TJSThread_SetMemoryError(in_thrd);
			goto memory_error3;
		}
		accessor = TJSObject_InvokePeekDirectAccessor(classe, frame.fLocal);
		if (accessor) {
			TJSScope_SetAccessor(frame.fScope, accessor);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	if (!TJSObject_InvokeAddVariables(in_thrd, frame.fLocal, frame.fScope, frame.fTJSFunction, context_object))
		goto memory_error4;

	if (!TJSThread_PushFrame(in_thrd, &frame)) {
		goto memory_error4;
	}
	TJSFunction_Use(frame.fTJSFunction, 1);
	TJSObject_GCLock(classe, self);
	TJSObject_GCLock(classe, frame.fThis);
	return slim_true;

memory_error4:
	TJSScope_Delete(frame.fScope);
memory_error3:
	TJSObject_GCUnlock(classe, frame.fLocal);
memory_error1:
	TJSRegArray_Finalize(&frame.fReg);
	return slim_false;
}

/* new func(); */

slim_bool
TJSFunctionObject_Construct(TJSThread in_thrd, TJSObject in_this, TJSObject self,
							TJSRegArray *in_arg)
{
	slim_bool b;
	TJSObject context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	context_object = TJSFunctionObject_ContextObject(classe, self);
	in_this = JSObjectObject_NewFObj(in_thrd, context_object, JS_OBJ_GCLOCK, self);
	if (!in_this)
		return slim_false;
#ifdef SLIM_CONFIG_DEBUG
	if (TJSObject_Class(classe, self)->fID == SLIM_OBJCLASS_JS_FUNCTION) {
		TJSFunction func = TJSFunctionObject_TJSFunction(classe, self);
		TFixedString name = TJSFunction_FuncName(func);
		iTJSObject *iself, *ithis;
		if (!name) {
			iself = TJSObject_Locate(classe, self);
			name = iself->fDebugObjectName;
			TJSObject_Unlocate(classe, self);
		}
		if (name)
			name = FixedString_NewFS(name);
		else
			name = FixedString_NewSS(SLIM_T("anonymous"), 9);
		if (name) {
			ithis = TJSObject_Locate(classe, in_this);
			SLIM_ASSERT(ithis->fDebugObjectName == slim_nil);
			ithis->fDebugObjectName = name;
			TJSObject_Unlocate(classe, in_this);
		}
	}
#endif
	b = TJSFunctionObject_Call(in_thrd, in_this, self, in_arg);
	TJSObject_GCUnlock(classe, in_this);
	return b;
}

/* Whether in_v belongs to self class */

slim_bool
TJSFunctionObject_HasInstance(TJSThread in_thrd, TJSObject self, TJSValue *in_v)
{
	TJSObject obj;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!TJSValue_IsObj(in_v))
		return slim_false;
	obj = TJSValue_Obj(in_v);
	TJSObject_InvokeGet(in_thrd, self, classe->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &v);
	if (!TJSValue_IsObj(&v)) {
		TJSValue_DeleteNTS(&v);
		TJSThread_SetTypeError_PropertyIsNotObject(in_thrd, SLIM_TKNAM_JSTOKEN_prototype);
		return slim_false;
	}
	self = TJSValue_Obj(&v);
	while((obj = TJSObject_Prototype(classe, obj)) != slim_nil) {
		if (TJSObject_Equal(classe, self, obj))
			return slim_true;
	} 
	return slim_false;
}

#define JSFunctionConstructor_Instanceof(classe, obj) \
	(TJSObject_Class((classe), (obj)) == (classe)->fJSFunctionObjectClass)

void
TJSFunctionObject_GCMark(TJSClass *in_class, TJSObject self)
{
	TJSFunction func;
	iTJSObject *iself;
	
	func = TJSFunctionObject_TJSFunction(in_class, self);
	TJSFunction_GCMark(func);

	iself = TJSObject_Locate(in_class, self);
	TJSObject_SetGCGray(in_class, iself->fValue.uFunction.fContextObject);
	TJSObject_Unlocate(in_class, self);
}

/* CCode object */

slim_char *
TJSCCodeObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Function;
}

slim_bool
TJSCCodeObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag,
					TJSValue *out_v)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	/*	JavaScript 1.4: deprecated arguments (of Function Object). */
	if (TFixedString_EqualFS(in_prop, classe->fFS_arguments)) {
		TJSValue_SetNull(out_v);
		return slim_true;
	}
	return TJSObject_Get(in_thrd, in_obj, in_prop, in_flag, out_v);
}

slim_bool
TJSCCodeObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	if (TFixedString_EqualFS(in_prop, classe->fFS_arguments)) {
		return slim_true;
	} else {
		return TJSObject_HasProperty(in_thrd, in_obj, in_prop, in_attr);
	}
}

slim_bool
TJSCCodeObject_Call(TJSThread in_thrd, TJSObject in_this, TJSObject self,
					TJSRegArray *in_arg)
{
	TJSFrame frame;
	TJSRegContainerArray container;
	TJSValue v;
	TJSClass *classe;
	iTJSObject *iobj;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&frame, 0, sizeof(TJSFrame));
#endif
	classe = TJSThread_JSClass(in_thrd);

	container = TJSThread_RegContainer(in_thrd);
	if (!TJSRegArray_Initialize(&frame.fReg, container, in_arg)) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_false;
	}

	if (!TJSRegArray_ConcatArg(in_thrd, &frame.fReg, in_arg)) {
		TJSRegArray_MakeEmpty(&frame.fReg);
		TJSRegArray_Finalize(&frame.fReg);
		return slim_false;
	}
	frame.fLocal = slim_nil;
	frame.fThis = in_this;
	frame.fScope = slim_nil;
	frame.fFObj = self;
	frame.fContextObject = slim_nil;
	frame.fTJSFunction = slim_nil;
	TJSObject_Value(classe, self, &v);
	frame.fCCode = TJSValue_CCodeInfo(&v)->fCCodeProc;
	frame.fPC = -1;
	frame.fInstructionState = JS_INST_STATE_INIT;
	frame.fCount = 0;
	frame.fFrameFlag = SLIM_JSFRAME_FLAG_NONE;
	iobj = TJSObject_Locate(classe, in_this);
	if ((iobj->fObjectFlag & (SLIM_JSOBJECT_FLAG_WRAPPER|SLIM_JSOBJECT_FLAG_USEDASTHIS)) == SLIM_JSOBJECT_FLAG_WRAPPER) {
		iobj->fObjectFlag |= SLIM_JSOBJECT_FLAG_USEDASTHIS;
		frame.fFrameFlag |= SLIM_JSFRAME_FLAG_THISISWRAPPER;
	}
	TJSObject_Unlocate(classe, in_this);
	frame.fFCType = TJSThread_CallType(in_thrd);
	frame.fFC.uCall.fUserData[0] = (slim_opaque)JS_FRAME_USERSTATE_INIT;
	frame.fFC.uCall.fDeleteProc = slim_nil;
	frame.fDebugData = slim_nil;
	SLIM_ASSERT(frame.fFCType == JS_F_CALL || frame.fFCType == JS_F_CONSTRUCT);

	if (!TJSThread_PushFrame(in_thrd, &frame)) {
		TJSRegArray_MakeEmpty(&frame.fReg);
		TJSRegArray_Finalize(&frame.fReg);
		return slim_false;
	}
	TJSObject_GCLock(classe, self);
	TJSObject_GCLock(classe, frame.fThis);
	return slim_true;
}

slim_bool
TJSCCodeObject_Construct(TJSThread in_thrd, TJSObject in_this, TJSObject self,
						 TJSRegArray *in_arg)
{
	slim_bool b;
	TJSObject context_object;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	context_object = TJSCCodeObject_ContextObject(classe, self);
	in_this = JSObjectObject_NewFObj(in_thrd, context_object, JS_OBJ_GCLOCK, self);
	if (!in_this)
		return slim_false;
	b = TJSCCodeObject_Call(in_thrd, in_this, self, in_arg);
	TJSObject_GCUnlock(classe, in_this);
	return b;
}

void
TJSCCodeObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
}

void
TJSCCodeObject_GCMark(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;

	iself = TJSObject_Locate(in_class, self);
	TJSObject_SetGCGray(in_class, iself->fValue.uCCode.fContextObject);
	TJSObject_Unlocate(in_class, self);
}

#define JSCCodeConstructor_Instanceof(classe, obj) \
	(TJSObject_Class((classe), (obj))->fID == SLIM_OBJCLASS_JS_CCODE)

/* */

TJSFunction
TJSFunctionObject_TJSFunction(TJSClass *in_class, TJSObject self)
{
	TJSValue v;

	TJSObject_Value(in_class, self, &v);
	SLIM_ASSERT(TJSValue_IsFunction(&v));
	return TJSValue_Function(&v);
}

slim_int
TJSFunctionObject_FuncFlag(TJSClass *in_class, TJSObject self)
{
	TJSValue v;

	if (JSFunctionConstructor_Instanceof(in_class, self)) {
		TJSObject_Value(in_class, self, &v);
		return TJSFunction_Flag(TJSValue_Function(&v));
	} else {
		SLIM_ASSERT(JSCCodeConstructor_Instanceof(in_class, self));
		return SLIM_FLAG_NONE;
	}
}

TJSObject
TJSFunctionObject_ContextObject(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TJSObject context_object;

	SLIM_ASSERT(JSFunctionConstructor_Instanceof(in_class, self));
	iself = TJSObject_Locate(in_class, self);
	context_object = iself->fValue.uFunction.fContextObject;
	TJSObject_Unlocate(in_class, self);
	return context_object;
}

TJSObject
JSFunctionObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSFunction in_function, TJSScope in_scope)
{
	TJSObject self, internal_prototype;
	TJSValue v;
	TJSScope scope;
	TJSIDList *arg_list;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	SLIM_ASSERT(in_function != slim_nil);

	if (!in_scope) {
		TJSContext context;
		context = TJSContextObject_Context(classe, in_context_object);
		scope = JSScope_New(TJSContext_GObj(context), slim_nil);
		if (!scope) {
			TJSThread_SetMemoryError(in_thrd);
			return slim_nil;
		}
	} else {
		scope = in_scope;
		TJSScope_Use(scope, 1);
	}

	internal_prototype = TJSContextObject_FunctionPrototype(classe, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (!self) {
		TJSScope_Delete(scope);
		return slim_nil;
	}
	TJSValue_SetFunction(&v, in_function, in_context_object);
	TJSObject_SetValue(classe, self, &v);
	TJSFunction_Use(in_function, 1);
	TJSObject_SetPrototype(classe, self, internal_prototype);
	SLIM_ASSERT(scope);
	TJSObject_SetScope(classe, self, scope);
	TJSObject_SetClass(classe, self, classe->fJSFunctionObjectClass);

	/* function.prototype = delay prototype */
	TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)classe->fJSDelayPrototype_New);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_prototype, &v, JS_A_DONTDELETE))
		goto memory_error1;

	/* function.length */
	arg_list = TJSFunction_ArgLocate(in_function);
	TJSValue_SetInt(&v, TJSIDList_Length(arg_list));
	TJSFunction_ArgUnlocate(in_function);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_length, &v, JS_A_READONLY | JS_A_DONTENUM | JS_A_DONTDELETE))
		goto memory_error1;

	return self;

memory_error1:
	TJSObject_GCUnlock(classe, self);
	return slim_nil;
}

TJSObject
JSFunctionObject_NewSS(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSScope in_scope, slim_char *in_args_s, slim_int in_args_len,
					   slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_codetype, slim_int in_func_flag)
{
	TJSFunction tfunc;
	TJSObject self;

	tfunc = JSFunction_NewSS(in_thrd, in_args_s, in_args_len, in_s, in_l, in_line, in_codetype, in_func_flag);
	if (!tfunc)
		return slim_nil;
	self = JSFunctionObject_New(in_thrd, in_context_object, in_state, tfunc, in_scope);

	if (self != slim_nil) {
		TJSFunction_SetGCFlag(tfunc);
	}
	TJSFunction_Delete(tfunc);
	return self;
}

TJSObject
JSFunctionObject_NewBin(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSScope in_scope, 
					   slim_char *in_s, slim_int in_l, slim_int in_codetype, slim_int in_func_flag)
{
	TJSFunction tfunc;
	TJSObject self;
	slim_int err;

	err = JSFunction_NewBin(in_thrd, in_s, in_l, in_codetype, in_func_flag, &tfunc);
	if (err != SLIM_E_OK)
		return slim_nil;
	SLIM_ASSERT(TJSFunction_CodeType(tfunc) == in_codetype);
	self = JSFunctionObject_New(in_thrd, in_context_object, in_state, tfunc, in_scope);

	if (self != slim_nil) {
		TJSFunction_SetGCFlag(tfunc);
	}
	TJSFunction_Delete(tfunc);
	return self;
}

/*
	return slim_true	->	success
	return slim_false	->	memory error or type error. 
*/

slim_bool
TJSFunctionObject_InvokeCall(TJSThread in_thrd, TJSObject in_this, TJSObject self,
					 TJSRegArray *in_reg)
{
	js_method_call proc;
	iTJSObject *iobj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	iobj = TJSObject_Locate(classe, self);
	proc = iTJSObject_Class(iobj)->fCall;
	TJSObject_Unlocate(classe, self);

	if (!proc) {
		TJSThread_SetTypeError(in_thrd);
		return slim_false;
	}
	TJSThread_SetCallType(in_thrd, JS_F_CALL);
	return (*proc)(in_thrd, in_this, self, in_reg);
}

slim_bool
TJSFunctionObject_InvokeCall_V(TJSThread in_thrd, TJSObject in_this, TJSObject self,
					 TJSRegArray *in_reg, TJSListVisitN *inout_visit)
{
	js_method_call proc;
	iTJSObject *iobj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	iobj = TJSObject_VisitNAt(&classe->fObjList, self, inout_visit);
	proc = iTJSObject_Class(iobj)->fCall;

	if (!proc) {
		TJSThread_SetTypeError(in_thrd);
		return slim_false;
	}
	TJSThread_SetCallType(in_thrd, JS_F_CALL);
	return (*proc)(in_thrd, in_this, self, in_reg);
}

slim_bool
TJSFunctionObject_InvokeConstruct(TJSThread in_thrd, TJSObject in_this, TJSObject self,
						  TJSRegArray *in_reg)
{
	js_method_construct proc;
	iTJSObject *iobj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	iobj = TJSObject_Locate(classe, self);
	proc = iTJSObject_Class(iobj)->fConstruct;
	TJSObject_Unlocate(classe, self);

	if (!proc) {
		TJSThread_SetTypeError(in_thrd);
		return slim_false;
	}
	TJSThread_SetCallType(in_thrd, JS_F_CONSTRUCT);
	return (*proc)(in_thrd, in_this, self, in_reg);
}

slim_bool
TJSFunctionObject_InvokeConstruct_V(TJSThread in_thrd, TJSObject in_this, TJSObject self,
						  TJSRegArray *in_reg, TJSListVisitN *inout_visit)
{
	js_method_construct proc;
	iTJSObject *iobj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	iobj = TJSObject_VisitNAt(&classe->fObjList, self, inout_visit);
	proc = iTJSObject_Class(iobj)->fConstruct;

	if (!proc) {
		TJSThread_SetTypeError(in_thrd);
		return slim_false;
	}
	TJSThread_SetCallType(in_thrd, JS_F_CONSTRUCT);
	return (*proc)(in_thrd, in_this, self, in_reg);
}

slim_bool
TJSFunctionObject_InvokeHasInstance(TJSThread in_thrd, TJSObject self, TJSValue *in_v)
{
	js_method_has_instance proc;
	iTJSObject *iobj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	iobj = TJSObject_Locate(classe, self);
	proc = iTJSObject_Class(iobj)->fHasInstance;
	TJSObject_Unlocate(classe, self);

	if (!proc) {
		TJSThread_SetTypeError(in_thrd);
		return slim_false;
	}
	return (*proc)(in_thrd, self, in_v);
}

/* c method function object */

TJSObject
JSCCodeObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSObject in_proto, TJSScope in_scope,
	TJSCCodeInfo *in_ccode_info, slim_opaque in_data)
{
	TJSObject self, internal_prototype;
	iTJSObject *iobj;
	TJSValue v;
	slim_bool b;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (in_ccode_info == classe->fJSFunctionPrototype) {
		internal_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	} else {
		internal_prototype = TJSContextObject_FunctionPrototype(classe, in_context_object);
	}
	self = JSObject_New(in_thrd, in_state);
	if (!self) {
		return slim_nil;
	}
	iobj = TJSObject_Lock(classe, self);
	iobj->fValue.uCCode.fCCodeInfo = in_ccode_info;
	iobj->fValue.uCCode.fPreCheckData = in_data;
	iobj->fValue.uCCode.fContextObject = in_context_object;
	/* set self.[[prototype]] */
	iobj->fPrototype = internal_prototype;
	TJSObject_Unlock(classe, self);
	TJSObject_SetScope(classe, self, in_scope);
	TJSScope_Use(in_scope, 1);
	TJSObject_SetClass(classe, self, classe->fJSCCodeObjectClass);

	/* set self.length */
	TJSValue_SetInt(&v, in_ccode_info->fArgc);
	if (!TJSObject_Put(in_thrd, self, classe->fFS_length, &v, JS_A_READONLY | JS_A_DONTENUM | JS_A_DONTDELETE))
		goto memory_error;

	if (in_proto) {
		/* in_proto.constructor = self */
		TJSValue_SetObj(&v, classe, self);
		if (!TJSObject_Put(in_thrd, in_proto, classe->fFS_constructor, &v, JS_A_DONTENUM)) {
			goto memory_error;
		}
		TJSValue_SetObj(&v, classe, in_proto);
	} else {
		TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)classe->fJSDelayPrototype_New);
	}
	/* self.prototype = in_proto */
	b = TJSObject_Put(in_thrd, self, classe->fFS_prototype, &v, JS_A_READONLY | JS_A_DONTENUM | JS_A_DONTDELETE);
	if (!b)
		goto memory_error;
	return self;

memory_error:
	TJSObject_GCUnlock(classe, self);
	return slim_nil;
}

slim_opaque
TJSCCodeObject_PreCheckData(TJSClass *in_class, TJSObject in_obj)
{
	TJSValue value;
	SLIM_ASSERT(JSCCodeConstructor_Instanceof(in_class, in_obj));
	TJSObject_Value(in_class, in_obj, &value);
	return value.uCCode.fPreCheckData;
}

void
TJSCCodeObject_SetPreCheckData(TJSClass *in_class, TJSObject self, slim_opaque in_data)
{
	iTJSObject *iself;
	iself = TJSObject_Locate(in_class, self);
	iself->fValue.uCCode.fPreCheckData = in_data;
	TJSObject_Unlocate(in_class, self);
}

TJSObject
TJSCCodeObject_ContextObject(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TJSObject context_object;

	SLIM_ASSERT(JSCCodeConstructor_Instanceof(in_class, self));
	iself = TJSObject_Locate(in_class, self);
	context_object = iself->fValue.uCCode.fContextObject;
	TJSObject_Unlocate(in_class, self);
	return context_object;
}

/* Function Construct */
/* global.Function */

void
TJSGlobalObject_Function(TJSThread in_thrd, TJSObject in_this,
						 TJSObject in_function, TJSRegArray *in_reg)
{
	slim_int argc, i, len, args_len;
	slim_char *str, *args_str;
	TJSString ts, args;
	TJSObject obj, context_object;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	argc = TJSRegArray_Length(in_reg);
	for(i = 0; i < argc - 1; i++) {
		if (!TJSRegArray_ToString(in_thrd, in_reg, i))
			return;
	}

	/* function body */

	if (argc == 0)
		argc = 1;
	ts = TJSRegArray_ToStringDefaultSS(in_thrd, in_reg, argc - 1, slim_nil, 0);
	if (!ts)
		return;

	/* Formal Parameter List */

	args = TJSRegArray_MakeConcatString(in_reg, 0, argc - 2, SLIM_T(","), 1);
	if (!args) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	/* new function object */
	args_str = TJSString_Lock(args);
	args_len = TJSString_Length(args);
	str = TJSString_Lock(ts);
	len = TJSString_Length(ts);
	obj = JSFunctionObject_NewSS(in_thrd, context_object, JS_OBJ_GCLOCK, slim_nil /* global scope */,
		args_str, args_len, str, len, 1, JS_CODETYPE_FUNCTIONDECLARATION, SLIM_FLAG_NONE);
	TJSString_Unlock(ts);
	TJSString_Unlock(args);
	TJSString_Delete(args);

	if (obj) {
		TJSThread_ReturnSetObj(in_thrd, obj);
		TJSObject_GCUnlock(classe, obj);
	}
}

/* function_instance.prototype */

TJSObject
JSFunctionInstancePrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject prototype, object_prototype;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	prototype = JSObject_New(in_thrd, in_state);
	if (!prototype)
		return prototype;
	TJSObject_SetClass(classe, prototype, classe->fJSObjectObjectClass);	
	TJSObject_SetPrototype(classe, prototype, object_prototype);
	return prototype;
}

/* Function.prototype */

void
TJSFunctionPrototype_Prototype(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							  TJSRegArray *in_reg)
{
	TJSThread_ReturnSetUndefined(in_thrd);
}

TJSObject
JSFunctionPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	obj = JSCCodeObject_New(in_thrd, in_context_object, in_state, slim_nil, slim_nil, classe->fJSFunctionPrototype, slim_nil);
	return obj;
}

void
TJSFunctionPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							  TJSRegArray *in_reg)
{
	TJSString result;
	TJSClass *classe;
	TJSFunction tfunc;
	TJSValue v;
	TJSStringFormatCookie cookie;
	slim_bool ok;

	classe = TJSThread_JSClass(in_thrd);

	if (JSFunctionConstructor_Instanceof(classe, in_this)) {
		tfunc = TJSFunctionObject_TJSFunction(classe, in_this);
		result = TJSFunction_MakeString(tfunc);
	} else if (JSCCodeConstructor_Instanceof(classe, in_this)) {
		TJSObject_Value(classe, in_this, &v);
		result = JSString_NewCS(SLIM_T("function "));
		if (result) {
			TJSString_StartFormat(result, &cookie);
			ok = TJSString_FormatCS(result, &cookie, v.uCCode.fCCodeInfo->fFuncName);
			ok = ok && TJSString_FormatCS(result, &cookie, SLIM_T("() { [native code] }"));
			TJSString_EndFormat(result, &cookie);
			if (!ok) {
				TJSString_Delete(result);
				TJSThread_SetMemoryError(in_thrd);
				return;
			}
		}
	} else {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	if (result)
		TJSThread_ReturnSetTS(in_thrd, result);
	else
		TJSThread_SetMemoryError(in_thrd);
}

/*
	func.call(obj, arg0, arg1, ... )
	-> obj.func(arg0, arg1, ... )
 */

void
TJSFunctionPrototype_call(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						  TJSRegArray *in_reg)
{
	TJSObject obj, context_object;
	TJSValue v;
	TJSClass *classe;
	slim_int state;

	classe = TJSThread_JSClass(in_thrd);

	state = TJSThread_FrameUserState(in_thrd);
	switch(state) {
	case JS_FRAME_USERSTATE_INIT:
		if (!TJSObject_IsFunction(classe, in_this)) {
			TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
			break;
		}
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		TJSRegArray_GetItem(in_reg, 0, &v);
		if (TJSValue_IsUndefined(&v) || TJSValue_IsNull(&v)) {
			obj = TJSContextObject_GlobalObject(classe, context_object);
			TJSObject_GCLock(classe, obj);
		} else {
			obj = JSObject_NewVal(in_thrd, context_object, JS_OBJ_GCLOCK, &v);
			if (!obj)
				break;
		}
		if (TJSRegArray_Length(in_reg) > 0) {
			in_reg->fArgc = TJSRegArray_Length(in_reg) - 1;
		} else {
			/* prepare for return */
			TJSValue_SetUndefined(&v);
			if (TJSRegArray_Append(in_reg, &v) < 0) {
				TJSThread_SetMemoryError(in_thrd);
				break;
			}
			in_reg->fArgc = 0;
		}
		in_reg->fRet = 0;
		in_reg->fRefSize = 1;
		TJSThread_SetFrameUserState(in_thrd, 1);
		TJSThread_EndVisitCode(in_thrd);
		TJSFunctionObject_InvokeCall(in_thrd, obj, in_this, in_reg);
		/* don't care error */
		TJSThread_BeginVisitCode(in_thrd);
		TJSObject_GCUnlock(classe, obj);
		break;
	case 1:
		TJSRegArray_GetItem(in_reg, 0, &v);
		TJSValue_Use(&v, &v);
		TJSThread_ReturnSet(in_thrd, &v);
		break;
	}
}

/*
	func.apply(obj, array) -> obj.func(array[0], array[1], ... );
 */

void
TJSFunctionPrototype_apply(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSValue v;
	TJSObject obj;
	slim_word l;
	slim_int i, state;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	state = TJSThread_FrameUserState(in_thrd);
	switch(state) {
	case JS_FRAME_USERSTATE_INIT:
		if (!TJSObject_IsFunction(classe, in_this)) {
			TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
			return;
		} else if (!TJSRegArray_SetLength(in_reg, 2)) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		TJSRegArray_GetItem(in_reg, 1, &v);
		if (TJSValue_IsUndefined(&v) || TJSValue_IsNull(&v)) {
			TJSRegArray_TidyLast(in_reg);
			/* no return */
		} else if (!TJSValue_IsObj(&v) ||
			(!JSArgumentsConstructor_Instanceof(classe, TJSValue_Obj(&v)) &&
			 !JSArrayConstructor_Instanceof(classe, TJSValue_Obj(&v)))) {
			TJSThread_SetTypeError_Apply(in_thrd);
			return;
		} else {
			obj = TJSValue_Obj(&v);
			TJSObject_GCLock(classe, obj);
			TJSRegArray_TidyLast(in_reg);
			l = TJSArrayObject_GetLength(in_thrd, obj);
			for(i = 0; i < l; i++) {
				TJSObject_InvokeGetIndex(in_thrd, obj, i, &v);
				if (TJSRegArray_Put(in_thrd, in_reg, &v) < 0) {
					TJSObject_GCUnlock(classe, obj);
					return;
				}
			}
			TJSObject_GCUnlock(classe, obj);
		}
		TJSFunctionPrototype_call(in_thrd, in_this, in_function, in_reg);
		break;
	case 1:
		TJSRegArray_GetItem(in_reg, 0, &v);
		TJSValue_Use(&v, &v);
		TJSThread_ReturnSet(in_thrd, &v);
		break;
	}
}

slim_bool
TJSFunctionPrototype_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCCodeObj(in_thrd, self, in_context_object, classe->fJSFunctionPrototype_DelayCCodeObjTable,
		classe->fJSFunctionPrototype_Size_DelayCCodeObjTable);
}
#endif /* end !SLIM_CONFIG_LOOM */
