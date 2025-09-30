/*
	loom_jsobj.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

/* TJSObject */
static iTJSObject *
iTJSObject_PeekRealTJSObject(iTJSObject *self)
{
    iTJSObject *jso;
    if (jsFCellObject_BelongsToGlobalClass(iTJSObject_CellObject(self))) {
        jsFCellGlobal *g = sii_reint_cast(jsFCellGlobal *, self);
        sii_opaque o = jsFCellGlobal_PeekNativeObject(g);
        jso = sii_reint_cast(iTJSObject *, o);
    } else {
        jso = self;
    }
    return jso;
}

slim_int
iTJSObject_GCLockCount(iTJSObject *self)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    return jso->fGCLockCount;
}

slim_opaque
iTJSObject_GetBind(iTJSObject *self)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    return (slim_opaque)jso->fValue.uBase.fType;
}

slim_pix
iTJSObject_GetBindPix(iTJSObject *self)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    return (slim_pix)jso->fValue.uIntpair.fInt1;
}

slim_int
iTJSObject_GetInterface(iTJSObject *self)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    return jso->fUserData1;
}

slim_pix
iTJSObject_GetWindowPix(iTJSObject *self)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    return (slim_pix)jso->fValue.uIntpair.fInt2;
}

void
iTJSObject_SetBind(iTJSObject *self, slim_opaque in_bind)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    jso->fValue.uBase.fType = (slim_int)in_bind;
}

void
iTJSObject_SetBindPix(iTJSObject *self, slim_pix in_bind_pix)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    jso->fValue.uIntpair.fInt1 = (slim_int)in_bind_pix;
}

void
iTJSObject_SetClass(iTJSObject *self, TJSObjectClass *in_class)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    jso->fClass = in_class;
}

void
iTJSObject_SetInterface(iTJSObject *self, slim_int in_interface)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    jso->fUserData1 = (slim_short)in_interface;
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_DP(("iTJSObject_SetInterface: IFType: %d %08x", in_interface, self));
#endif
}

void
iTJSObject_SetPrototype(iTJSObject *self, TJSObject in_prototype)
{
    jsbFObject_SetPrototype(iTJSObject_CellObject(self), iTJSObject_CellObject(in_prototype));
}

void
iTJSObject_SetWindowPix(iTJSObject *self, slim_pix in_window_pix)
{
    iTJSObject *jso;
    jso = iTJSObject_PeekRealTJSObject(self);
    jso->fValue.uIntpair.fInt2 = (slim_int)in_window_pix;
}

void
iTJSObject_SetYoung(iTJSObject *self, slim_int in_gen)
{
	SLIM_ASSERT(0);
}

slim_int
iTJSObject_Young(iTJSObject *self)
{
	SLIM_ASSERT(0);
	return 0; /* ugh!; */
}

slim_int
TJSObject_ApplyOperator(TJSThread in_thrd, TJSObject self, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, jsFValue *out_value)
{
	SLIM_ASSERT(0);
	return 0; /* ugh!; */
}

slim_int
TJSObject_CanPut(TJSThread in_thrd, TJSObject self, jsbFBindString *in_prop, TJSCanPutInfo *out_canput)
{
	jsFValue val;
	slim_int canput, err_code;
	jsbFThread *jsb_thread;
	jsFPropertyRef_EError eerror;
	jsFPropertyRef propref;

	val = jsFValue_ValueOfString(in_prop);

	jsb_thread = sii_reint_cast(jsbFThread *, in_thrd->fThread);
	eerror = jsFCellObject_GetRefK(iTJSObject_CellObject(self), jsb_thread, val, &propref);
    if (eerror == jsFPropertyRef_E_FATAL) {
		return SLIM_E_GENERIC;
	}

	if (eerror == jsFPropertyRef_E_FOUND) {
		canput= JS_A_NORMAL;
		if (propref.fOwnPropertyRef[propref.fPropertyIndexForGet].fPropertyFlag & jsFProperty_FLAG_READONLY) {
			canput |= JS_A_READONLY;
		}
		if (jsFPropertyRef_IsGetterSetter(&propref)) {
			canput |= JS_A_GETTERSETTER;
		}
		out_canput->fAttrFlag = canput;
		err_code = SLIM_E_OK;
	} else {
		err_code = SLIM_E_NOTFOUND;
	}
	return err_code;
}

slim_int
TJSObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	SLIM_ASSERT(0);
	return 0; /* ugh!; */
}

slim_bool
TJSObject_Delete(TJSThread in_thrd, TJSObject self, TFixedString in_prop)
{
	SLIM_ASSERT(0);
	return slim_false; /* ugh!; */
}

slim_int
TJSObject_Enumerate(TJSThread in_thrd, TJSObject self, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	jsFCellObject *cell;
	jsFPropertyTable *table;
	jsFPropertyTableIter iter;
	jsFProperty *prop;
	sii_wchar *name;
	sii_char *conv_name;
	sii_int len, conv_len;

	SLIM_ASSERT(self);

	cell = iTJSObject_CellObject(self);
	table = cell->fPropertyTable;
	if (table == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	iter.fIndex = inout_enum->fEnumData;

	while (jsFPropertyTable_IterValid(table, &iter)) {
		prop = jsFPropertyTable_IterPeek(table, &iter);
		jsFPropertyTable_IterNext(table, &iter);
		if ((prop->fPropFlag & jsFProperty_FLAG_DONTENUM) == 0) {
			inout_enum->fEnumData = iter.fIndex;
			name = jsFCellString_GetBuffer(prop->fPropName);
			len = jsFCellString_Length(prop->fPropName);
			conv_name = JSUtil_NewArchCharSetSSFromUTF16SS(name, len, TJSThread_CharSet(in_thrd), &conv_len);
			if (conv_name == sii_nil) {
				return SLIM_E_NOMEM;
			}
			*out_next_id = FixedString_NewSS(conv_name, conv_len);
			JSUtil_DeleteArchCharSetSS(conv_name);
			if (*out_next_id == slim_nil) {
				return SLIM_E_NOMEM;
			}
			return SLIM_E_OK;
		}
	}

	return SLIM_E_NOTFOUND;
}


slim_bool
TJSCell_BelongsToTJSClassGC(TJSCell self)
{
	slim_bool belongs;
	jsbFObject *o;

	belongs = slim_false;
	if (self->fValueType == jsFValue_TYPE_OBJECT) {
		o = sii_down_cast(jsbFObject *, self);
		belongs = jsFCellObject_BelongsToJSObjectClass(o);
		belongs |= jsFCellObject_BelongsToCCodeObjectClass(o);
		belongs |= jsFCellObject_MatchesRedirectObjClass(o);
	}
	return belongs;
}

static slim_bool
TJSClass_AppendMarkArray(TJSClass *self)
{
	slim_bool has_space = slim_true;
	if (self->fItems >= TJSMarkArray_Length(&self->fMark)) {
		SLIM_ASSERT(self->fItems == TJSMarkArray_Length(&self->fMark));
		if (TJSMarkArray_Append(&self->fMark, slim_nil) == -1)
			has_space = slim_false;
	}
	return has_space;
}

static slim_bool
TJSGCRootCellList_Lock(TJSGCRootCellList *self, TJSCell in_cell)
{
	slim_pix pix;
	TListVisit visit;
	iTJSGCRootItem *cur, *item;
	iTJSGCRootItem new_item;
	TJSGCRootItem new_pix;
	slim_int length, i;

	if (!TJSGCRootCellList_IsEmpty(self)) {
		pix = TSpecList_First(self);
		if (!TJSGCRootCellList_BeginVisit(self, pix, &visit))
			return slim_false;
		item = slim_nil;
		cur = TJSGCRootCellList_VisitFirst(self, &visit);
		length = TJSGCRootCellList_Length(self);
		for (i = 0; (i < length) && !item; i++) {
			if (cur->fCell == in_cell) {
				item = cur;
				break;
			}
			if (i < (length - 1))
				cur = TJSGCRootCellList_VisitNext(self, &visit);
		}
		if (item) {
			item->fGCLockCount++;
			TJSGCRootCellList_EndVisit(self, &visit);
			return slim_true;
		} else {
			TJSGCRootCellList_EndVisit(self, &visit);
		}
	}

	new_item.fCell = in_cell;
	new_item.fGCLockCount = 1;
	new_pix = TJSGCRootCellList_Append(self, &new_item);

	return (new_pix != slim_nil);
}

static void
TJSGCRootCellList_Unlock(TJSGCRootCellList *self, TJSCell in_cell)
{
	TJSGCRootItem item_pix;
	iTJSGCRootItem *item_p;
	slim_bool found, last_one;
	slim_int length, i;

	found = slim_false;
	last_one = slim_false;
	SLIM_ASSERT(!TJSGCRootCellList_IsEmpty(self));
	item_pix = TJSGCRootCellList_First(self);
	length = TJSGCRootCellList_Length(self);
	for (i = 0; (i < length) && !found; i++) {
		item_p = TJSGCRootCellList_LocateItem(self, item_pix);
		if (item_p->fCell == in_cell) {
			found = slim_true;
			last_one = (item_p->fGCLockCount == 1);
			TJSGCRootCellList_UnlocateItem(self, item_pix);
			break;
		}
		TJSGCRootCellList_UnlocateItem(self, item_pix);
		if (i < (length - 1))
			item_pix = TJSGCRootCellList_Next(self, item_pix);
	}
	SLIM_ASSERT(found);
	if (last_one) {
		TJSGCRootCellList_Remove(self, item_pix);
	} else {
		item_p = TJSGCRootCellList_LocateItem(self, item_pix);
		item_p->fGCLockCount--;
		TJSGCRootCellList_UnlocateItem(self, item_pix);
	}
}

slim_bool
TJSCell_GCLock(TJSClass *in_class, TJSCell self)
{
	slim_int lock_count;
	slim_int lock_count_after;
	TJSObject o;

	if (!self)
		return slim_true;
	if (!TJSCell_BelongsToTJSClassGC(self)) {
		return TJSGCRootCellList_Lock(&in_class->fGCRootList.fList, self);
	}
	o = (TJSObject)self;
	lock_count = o->fGCLockCount;
	lock_count_after = lock_count + 1;
	SLIM_ASSERT(lock_count_after >= 0);
	SLIM_ASSERT(o->fClass);
	if (lock_count == 0 && lock_count_after > 0) {
		if (!TJSObject_IsChained(o)) {
			if (!TJSClass_AppendMarkArray(in_class))
				return slim_false;
			TJSGCRootList_Append(&in_class->fGCRootList, o);
			in_class->fItems++;
		}
	}
	o->fGCLockCount = lock_count_after;
	return slim_true;
}

void
TJSCell_GCUnlock(TJSClass *in_class, TJSCell self)
{
	slim_int lock_count_after;
	TJSObject o;

	if (!self)
		return;
	if (!TJSCell_BelongsToTJSClassGC(self)) {
		TJSGCRootCellList_Unlock(&in_class->fGCRootList.fList, self);
		return;
	}
	o = (TJSObject)self;
	lock_count_after = o->fGCLockCount - 1;
	SLIM_ASSERT(lock_count_after >= 0);
	o->fGCLockCount = lock_count_after;
}

slim_bool
TJSObject_Get(TJSThread self, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, jsFValue *out_v)
{
	jsbFBindContext *bind_context;
	jsbFBindString *prop_string;
	jsFValue val;
	sii_wchar *name;
	slim_int charset, name_len;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT_GET);
	/* TODO: in_flag */
	charset = TJSThread_CharSet(self);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(TFixedString_Lock(in_prop), TFixedString_Length(in_prop), charset, &name_len);
	TFixedString_Unlock(in_prop);
	if (!name) {
		SLIM_FROM_POP();
		return sii_false;
	}

	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(self)->fBindContext);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, name, name_len);
	if (!prop_string) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}

	val = jsFCellObject_Get(sii_reint_cast(jsFCellObject *, in_obj), sii_reint_cast(jsbFThread *, self->fThread), jsFValue_ValueOfString(prop_string));
	if (jsFValue_IsVoid(val)) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}
	*(sii_reint_cast(jsFValue *, out_v)) = val;

	JSUtil_DeleteUTF16SS(name);
	SLIM_FROM_POP();
	return slim_true;
}

slim_bool
TJSObject_HasProperty(TJSThread self, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	jsFValue v;

	return TJSObject_Get(self, in_obj, in_prop, JS_OBJECTGET_FLAG_NONE, &v);
}

slim_bool
TJSObject_InvokeCanPut(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
	SLIM_ASSERT(0);
	return slim_false; /* ugh!; */
}

slim_bool
TJSObject_InvokeDefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	SLIM_ASSERT(0);
	return slim_false; /* ugh!; */
}

slim_int
TJSObject_InvokeDefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object)
{
	return TJSObjectObject_DefineGetterSetter(in_thread, self, in_prop, in_getter_object, in_setter_object);
}

slim_bool
TJSObject_InvokeDelete(TJSThread in_thrd, TJSObject self, TFixedString in_prop)
{
	SLIM_ASSERT(0);
	return slim_false; /* ugh!; */
}

slim_bool
TJSObject_InvokeGet(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, jsFValue *out_v)
{
	slim_bool ret;

	/* TODO: in_flag */
	ret = TJSObject_InvokeGetSS(in_thrd, self, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), out_v);
	TFixedString_Unlock(in_prop);
	return ret;
}

slim_bool
TJSObject_InvokeGetSSW(TJSThread in_thrd, TJSObject self, sii_wchar *in_s, sii_int in_len, slim_int in_flag, jsFValue *out_v)
{
	jsbFBindContext *bind_context;
	jsbFBindString *prop_string;
	jsFValue val;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT_GETSSW);
	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, in_s, in_len);

	val = jsFCellObject_Get(sii_reint_cast(jsFCellObject *, self), sii_reint_cast(jsbFThread *, in_thrd->fThread), jsFValue_ValueOfString(prop_string));
	*(sii_reint_cast(jsFValue *, out_v)) = val;
	SLIM_FROM_POP();

	return slim_true;
}

slim_bool
TJSObject_InvokeGetSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, jsFValue *out_v)
{
	jsbFBindContext *bind_context;
	jsbFBindString *prop_string;
	jsFValue val;
	sii_wchar *name;
	slim_int charset, name_len;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT_INVOKEGETSS);
	charset = TJSThread_CharSet(in_thrd);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_len, charset, &name_len);
	if (!name) {
		SLIM_FROM_POP();
		return sii_false;
	}

	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, name, name_len);
	if (!prop_string) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}

	val = jsFCellObject_Get(sii_reint_cast(jsFCellObject *, self), sii_reint_cast(jsbFThread *, in_thrd->fThread), jsFValue_ValueOfString(prop_string));
	if (jsFValue_IsVoid(val)) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}
	*(sii_reint_cast(jsFValue *, out_v)) = val;

	JSUtil_DeleteUTF16SS(name);
	SLIM_FROM_POP();
	return slim_true;
}

slim_bool
TJSObject_InvokeHasProperty(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_attr)
{
	SLIM_ASSERT(0);
	return slim_false; /* ugh!; */
}

slim_bool
TJSObject_InvokeGetRefSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, jsbFBindString **out_name, jsFPropertyRef_EError *out_err, jsFPropertyRef *out_propref)
{
	*out_name = JSUtil_NewBindStringFromArchCharSetSS(in_thrd, in_s, in_len);
	if (!*out_name)
		return slim_false;
	*out_err = jsFCellObject_GetRef(iTJSObject_CellObject(self), sii_reint_cast(jsbFThread *, in_thrd->fThread), jsFValue_ValueOfString(*out_name), out_propref);
	if (*out_err == jsFPropertyRef_E_FATAL)
		return slim_false;
	return slim_true;
}

slim_bool
TJSObject_InvokePutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, jsFValue *in_v)
{
	return TJSObject_PutSS(in_thrd, self, in_s, in_l, in_v, JS_A_NORMAL);
}

slim_bool
TJSObject_InvokePutX(TJSThread in_thrd, TJSObject self, TFixedString in_prop, jsFValue *in_v, slim_int in_attr)
{
	/*
	 * In Loom, TJSObject_Put() doesn't invoke TJSObject_InvokeCanPut().
	 * So, there is no need of shortcut function.
	 */
	return TJSObject_Put(in_thrd, self, in_prop, in_v, in_attr);
}

slim_bool
TJSObject_InvokePutXSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, jsFValue *in_value, slim_int in_attr)
{
	/*
	 * In Loom, TJSObject_Put() doesn't invoke TJSObject_InvokeCanPut().
	 * So, there is no need of shortcut function.
	 */
	return TJSObject_PutSS(in_thrd, self, in_s, in_len, in_value, in_attr);
}

iTJSObject*
TJSObject_Locate(TJSClass *in_class, TJSObject self)
{
	return (iTJSObject*)self;
}

iTJSObject*
TJSObject_Lock(TJSClass *in_class, TJSObject self)
{
	return (iTJSObject*)self;
}

slim_bool
TJSObject_Put(TJSThread in_thrd, TJSObject self, TFixedString in_prop, jsFValue *in_v, slim_int in_attr)
{
	slim_bool ret;

	ret = TJSObject_PutSS(in_thrd, self, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), in_v, in_attr);
	TFixedString_Unlock(in_prop);
	return ret;
}

slim_bool
TJSObject_PutDelayCCodeObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSDelayCCodeObject *in_obj, slim_int in_size)
{
	TJSDelayCCodeObjectContext *context;
	SLIM_ASSERT(self->u.CellObjectObjectF.fDelayedFuncItemHandle);
	context = (TJSDelayCCodeObjectContext *)slim_handle_locate(self->u.CellObjectObjectF.fDelayedFuncItemHandle);
	context->fDelayedFuncItem = in_obj;
	context->fContextObject = in_context_object;
	slim_handle_unlocate(self->u.CellObjectObjectF.fDelayedFuncItemHandle);
	return slim_true;
}

slim_bool
TJSObject_PutSSW(TJSThread in_thrd, TJSObject self, sii_wchar *in_s, sii_int in_l, jsFValue *in_v, slim_int in_attr)
{
	jsbFBindContext *bind_context;
	jsbFBindString *prop_string;
	slim_int flag;

	flag = in_attr;   /* NOTE: jsFProperty_FLAG_ has same bits as JS_A_ */

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT_PUTSSW);
	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, in_s, in_l);
	if (!prop_string) {
		SLIM_FROM_POP();
		return slim_false;
	}

	if (!jsFCellObject_PutF(sii_reint_cast(jsFCellObject *, self), sii_reint_cast(jsbFThread *, in_thrd->fThread), jsFValue_ValueOfString(prop_string), *(sii_reint_cast(jsFValue *, in_v)), flag)) {
		SLIM_FROM_POP();
		return slim_false;
	}

	SLIM_FROM_POP();
	return slim_true;
}

slim_bool
TJSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, jsFValue *in_v, slim_int in_attr)
{
	jsbFBindContext *bind_context;
	jsbFBindString *prop_string;
	sii_wchar *name;
	slim_int charset, name_len, flag;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT_PUTSS);
	flag = in_attr;   /* NOTE: jsFProperty_FLAG_ has same bits as JS_A_ */

	charset = TJSThread_CharSet(in_thrd);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_l, charset, &name_len);
	if (!name) {
		SLIM_FROM_POP();
		return sii_false;
	}

	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	prop_string = jsbFBindContext_NewBindStringSS(bind_context, name, name_len);
	if (!prop_string) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}

	if (!jsFCellObject_PutF(sii_reint_cast(jsFCellObject *, self), sii_reint_cast(jsbFThread *, in_thrd->fThread), jsFValue_ValueOfString(prop_string), *(sii_reint_cast(jsFValue *, in_v)), flag)) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}

	JSUtil_DeleteUTF16SS(name);
	SLIM_FROM_POP();
	return slim_true;
}

slim_bool
TJSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr)
{
	jsbFBindContext *bind_context;
	jsbFBindString *val_string;
	sii_wchar *name;
	slim_int charset, name_len;
	jsFValue dom_val;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT_PUTSSSS);
	charset = TJSThread_CharSet(in_thrd);
	name = JSUtil_NewUTF16SSFromArchCharSetSS(in_s2, in_l2, charset, &name_len);
	if (!name) {
		SLIM_FROM_POP();
		return sii_false;
	}

	bind_context = sii_reint_cast(jsbFBindContext *, TJSThread_JSClass(in_thrd)->fBindContext);
	val_string = jsbFBindContext_NewBindStringSS(bind_context, name, name_len);
	if (!val_string) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}

	dom_val = jsFValue_ValueOfString(val_string);
	if (!TJSObject_PutSS(in_thrd, self, in_s, in_l, sii_reint_cast(jsFValue *, &dom_val), in_attr)) {
		JSUtil_DeleteUTF16SS(name);
		SLIM_FROM_POP();
		return slim_false;
	}

	JSUtil_DeleteUTF16SS(name);
	SLIM_FROM_POP();
	return slim_true;
}

TJSObjectClass*
TJSObject_Class(TJSClass *in_class, TJSObject self)
{
	iTJSObject *jso;
	TJSObjectClass *classe;

	jso = TJSObject_Locate(in_class, self);
	classe = jso->fClass;
	TJSObject_Unlocate(in_class, self);
	return classe;
}

void
TJSObject_SetClass(TJSClass *in_class, TJSObject self, TJSObjectClass *in_obj_class)
{
	iTJSObject *jso;
	jso = TJSObject_Locate(in_class, self);
	iTJSObject_SetClass(jso, in_obj_class);
	TJSObject_Unlocate(in_class, self);
}

void
TJSObject_SetPrototype(TJSClass *in_class, TJSObject self, TJSObject in_prototype)
{
    iTJSObject_SetPrototype(self, in_prototype);
}

void
TJSObject_SetValue(TJSClass *in_class, TJSObject self, TJSValue *in_v)
{
	iTJSObject *jso;
	jso = TJSObject_Locate(in_class, self);
	jso->fValue = *in_v;
	TJSObject_Unlocate(in_class, self);
}

void
TJSObject_Value(TJSClass *in_class, TJSObject self, TJSValue *out_v)
{
	iTJSObject *jso;
	jso = TJSObject_Locate(in_class, self);
	*out_v = jso->fValue;
	TJSObject_Unlocate(in_class, self);
}

slim_char*
TJSObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len)
{
	SLIM_ASSERT(0);
	return slim_nil;
}

void
TJSObject_Unlocate(TJSClass *in_class, TJSObject self)
{
	/* do nothing */
}

void
TJSObject_Unlock(TJSClass *in_class, TJSObject self)
{
	/* do nothing */
}

slim_bool
TJSObject_IsChained(TJSObject in_obj)
{
	return (in_obj->fPrev != slim_nil);
}

/* JSObject */
extern sii_bool TDOMObj_DOMObj__EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset);

void
JSObject__Tidy(jsFCell *self, jsFGlobalState *in_gs)
{
	TJSClass *js_class = slim_nil;
	TJSObject o = sii_down_cast(TJSObject, self);

	SLIM_ASSERT(o->fClass && o->fClass->fJSClass);
	js_class = o->fClass->fJSClass;
	if (TJSObject_IsChained(o)) {
		js_class = o->fClass->fJSClass;
		TJSGCRootList_Remove(&js_class->fGCRootList, o);
		js_class->fItems--;
	}
	if (o->fClass->fFinalize)
		(o->fClass->fFinalize)(js_class, o);
#ifdef SLIM_CONFIG_DEBUG
	if (o->fDebugObjectName)
		TFixedString_Delete(o->fDebugObjectName);
#endif
	jsFCellObject__Tidy(self, in_gs);
}

static sii_bool
JSObject__EnumerateExtraPropertyName(jsFCellObject *self, jsFState *in_js, jsFStringSet *inout_property_nameset)
{
	return TDOMObj_DOMObj__EnumerateExtraPropertyName(self, in_js, inout_property_nameset);
}

jsFCellObject *
JSObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_ROM jsFObjectClass JSObject_gClass = {
    &jsFCellObject_gClass,
    SII_VCNAM_JSID_Object,
};

SII_ROM jsFCellObject_vtbl JSObject_gVTable = {
    { JSObject__ValueVTable, JSObject__Tidy, JSObject__Mark, JSObject__CountChildCells, JSObject__GetNthField, sii_nil, },
    JSObject__GetOwnRef,
    JSObject__GetOwnRefK,
    JSObject__DefaultValue,
    JSObject__Construct,
    JSObject__Call,
    JSObject__ExecProgress,
    JSObject__InitialPrototype,
    JSObject__EnumerateExtraPropertyName,
    &JSObject_gClass,
};

static slim_bool
JSObject_Initialize(TJSObject self, jsFState *in_js, TJSClass *in_class)
{
    if (!jsFCellObject_Initialize(iTJSObject_CellObject(self), in_js))
        return slim_false;
	TJSObject_SetClass(in_class, self, &in_class->fJSObjectClass);
	self->fGCLockCount = 0;
	self->fPrev = self->fNext = slim_nil;
#ifdef SLIM_CONFIG_USE_HBBTV
	self->fHBBTVClass = -1;
#endif
#ifdef SLIM_CONFIG_DEBUG
	self->fDebugObjectName = slim_nil;
#endif
    return slim_true;
}

TJSObject
JSObject_NewX(TJSClass *in_class, jsbFHostContext *in_context)
{
    TJSObject o;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT);

	o = jsFState_NewCell(in_context->fDefaultState, sii_sizeof(*o));
    if (!o) {
		SLIM_FROM_POP();
        return slim_nil;
    }
    jsFCell_SetVTable(&o->u.CellObject.b, &JSObject_gVTable.b);
	if (!JSObject_Initialize(o, in_context->fDefaultState, in_class)) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	if (!TJSObject_GCLock(in_class, o)) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	SLIM_FROM_POP();
    return o;
}

TJSObject
JSObject_New(TJSThread in_thrd, slim_int in_state) /* in_state: SLIM_JSGC_GEN_TEMPORARY, SLIM_JSGC_GEN_PERMANENT */
{
    TJSObject o;
	TJSClass *classe;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_OBJECT);
	/* TODO: in_state */
	classe = TJSThread_JSClass(in_thrd);

	o = jsFState_NewCell(sii_reint_cast(jsbFThread *, in_thrd->fThread), sii_sizeof(*o));
    if (!o) {
		SLIM_FROM_POP();
        return slim_nil;
    }
    jsFCell_SetVTable(&o->u.CellObject.b, &JSObject_gVTable.b);
	if (!JSObject_Initialize(o, sii_reint_cast(jsbFThread *, in_thrd->fThread), classe)) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	if (!TJSObject_GCLock(classe, o)) {
		TJSThread_SetMemoryError(in_thrd);
		SLIM_FROM_POP();
		return slim_nil;
	}
	SLIM_FROM_POP();
    return o;
}

/* TJSObjectSet */
slim_bool
TJSObjectSet_Initialize(TJSClass *self)
{
	self->fItems = 0;
	self->fMark.fLength = 0;
	if (TJSMarkArray_Initialize(&self->fMark))
		return slim_true;
	else
		return slim_false;
}

void
TJSObjectSet_Finalize(TJSClass *self)
{
	TJSMarkArray_Finalize(&self->fMark);
}
#endif /* end SLIM_CONFIG_LOOM */
