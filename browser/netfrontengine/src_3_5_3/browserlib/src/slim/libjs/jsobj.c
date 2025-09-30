/*
	jsobj.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>

#ifndef SLIM_CONFIG_JSBIND_KEEPHASH
#define JSBindCache_Hash(obj, prop) (((slim_int)(obj) >> 6) ^ TFixedString_Hash(prop))
#define JSBindHit_Hash(obj, prop) (JSBindCache_Hash((obj), (prop)) & (JS_BIND_HIT_TABLE_SIZE - 1))
#define TJSBindHit_Entry(classe, obj, prop) (&(classe)->fBindHitTable[JSBindHit_Hash((obj), (prop))])
#define JSBindMiss_Hash(obj, prop) (JSBindCache_Hash((obj), (prop)) & (JS_BIND_MISS_TABLE_SIZE - 1))
#define TJSBindMiss_Entry(classe, obj, prop) (&(classe)->fBindMissTable[JSBindMiss_Hash((obj), (prop))])
#endif

static void
TJSBindCache_Initialize(TJSClass *in_class)
{
	slim_int i;

	for(i = 0; i < JS_BIND_HIT_TABLE_SIZE; i++)
		in_class->fBindHitTable[i].fiBind.fObject = slim_nil;
	for(i = 0; i < JS_BIND_MISS_TABLE_SIZE; i++) {
		in_class->fBindMissTable[i].fObject = slim_nil;
		in_class->fBindMissTable[i].fID = slim_nil;
	}
}

static void
TJSBindCache_Finalize(TJSClass *in_class)
{
	slim_int i;

	for(i = 0; i < JS_BIND_MISS_TABLE_SIZE; i++) {
		if (in_class->fBindMissTable[i].fObject)
			TFixedString_Delete(in_class->fBindMissTable[i].fID);
	}
}

void
TJSBindCache_CleanObject(TJSClass *in_class, TJSObject in_obj)
{
	slim_int i;

	for(i = 0; i < JS_BIND_HIT_TABLE_SIZE; i++) {
		if (in_class->fBindHitTable[i].fiBind.fObject == in_obj)
			in_class->fBindHitTable[i].fiBind.fObject = slim_nil;
	}
	for(i = 0; i < JS_BIND_MISS_TABLE_SIZE; i++) {
		if (in_class->fBindMissTable[i].fObject == in_obj) {
			in_class->fBindMissTable[i].fObject = slim_nil;
			TFixedString_Delete(in_class->fBindMissTable[i].fID);
		}
	}
}

void
TJSBindCache_CleanBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id)
{
	TJSBindHit *hit_table;
	TJSBindMiss *miss_table;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	slim_int hash;
	
	hash = (((slim_int)in_obj >> 6) ^ TFixedString_Hash(in_id));
	hit_table = &in_class->fBindHitTable[hash & (JS_BIND_HIT_TABLE_SIZE - 1)];
#else
	hit_table = TJSBindHit_Entry(in_class, in_obj, in_id);
#endif
	if (hit_table->fiBind.fObject == in_obj && TFixedString_EqualFS(hit_table->fiBind.fID, in_id))
		hit_table->fiBind.fObject = slim_nil;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	miss_table = &in_class->fBindMissTable[hash & (JS_BIND_MISS_TABLE_SIZE - 1)];
#else
	miss_table = TJSBindMiss_Entry(in_class, in_obj, in_id);
#endif
	if (miss_table->fObject == in_obj && TFixedString_EqualFS(miss_table->fID, in_id)) {
		miss_table->fObject = slim_nil;
		TFixedString_Delete(miss_table->fID);
	}
}

/* Singly-Linked List Container */

slim_bool
TJSSingleListContainer_Initialize(TJSSingleListContainer *self, slim_int in_size)
{
	slim_bool b;

	SLIM_FROM_PUSH(SLIM_JS_FROM_TJSLISTCONTAINER);
	b = TList_Initialize(&self->fBase, sizeof(TJSSingleListItemHolder), in_size);
	SLIM_FROM_POP();
	return b;
}

/* Singly-Linked List */

#define TJSSingleList_Locate(self,pix) ((TJSSingleListItemHolder *)TBag_Locate(&(self)->fContainer->fBase.fBase,(pix)))
#define TJSSingleList_Unlocate(self,pix) (TBag_Unlocate(&(self)->fContainer->fBase.fBase, (pix)))

static slim_pix
TJSSingleList_AppendX(TJSSingleList *self, TJSSingleListItemHolder **out_holder)
{
	slim_pix pix_new;
	TJSSingleListItemHolder *holder, *holder_last;
	TJSSingleListContainer *container = self->fContainer;

	pix_new = TBag_AllocHolder(&container->fBase.fBase, (TBagItemHolder **)&holder);
	if (pix_new == slim_pix_nil)
		return slim_pix_nil;
	container->fBase.fLength++;

	if (!container->fBase.fFirst)
		container->fBase.fFirst = pix_new;

	if (!self->fFirst) {
		self->fFirst = self->fLast = pix_new;
	} else {
		holder_last = TJSSingleList_Locate(self, self->fLast);
		holder_last->fNext = pix_new;
		TJSSingleList_Unlocate(self, self->fLast);
		self->fLast = pix_new;
	}
	*out_holder = holder;
	return pix_new;
}

/* API */

slim_bool
TJSSingleList_Initialize(TJSSingleList *self, TJSSingleListContainer *in_container)
{
	self->fContainer = in_container;
	self->fFirst = slim_pix_nil;
	self->fLast = slim_pix_nil;
	return slim_true;
}

void
TJSSingleList_Finalize(TJSSingleList *self)
{
	slim_pix pix, next;
	TJSSingleListContainer *container = self->fContainer;

	if (!self->fFirst) {
		SLIM_ASSERT(!self->fLast);
		return;
	}
	SLIM_ASSERT(self->fLast);

	pix = self->fFirst;
	while(pix) {
		next = TJSSingleList_Next(self, pix);
		TBag_Remove(&container->fBase.fBase, pix);
		container->fBase.fLength--;
		pix = next;
	}
	self->fFirst = self->fLast = slim_pix_nil;
	if (container->fBase.fLength == 0)
		container->fBase.fFirst = slim_pix_nil;
}

slim_pix
TJSSingleList_Next(TJSSingleList *self, slim_pix in_pix)
{
	TJSSingleListItemHolder *holder;
	slim_pix next;

	SLIM_ASSERT(in_pix);

	if (in_pix == self->fLast)
		return slim_pix_nil;
	holder = TJSSingleList_Locate(self, in_pix);
	next = holder->fNext;
	TJSSingleList_Unlocate(self, in_pix);
	SLIM_ASSERT(next);
	return next;
}

slim_pix
TJSSingleList_Append(TJSSingleList *self, void *in_item)
{
	slim_pix pix;
	TJSSingleListItemHolder *holder;
	void *p;
	TJSSingleListContainer *container = self->fContainer;

	pix = TJSSingleList_AppendX(self, &holder);
	if (pix) {
		if (in_item) {
			p = (slim_byte*)holder + container->fBase.fBase.fHeaderSize;
			slim_memcpy(p, in_item, container->fBase.fBase.fItemSize);
		}
		TJSSingleList_Unlocate(self, pix);
	}
	return pix;
}

slim_bool
TJSSingleList_BeginVisit(TJSSingleList *self, slim_pix in_pix, TJSSingleListVisit *out_visit)
{
#ifndef SLIM_CONFIG_REDUCE_MEMSET
	slim_memset(out_visit, 0, sizeof(TJSSingleListVisit));
#endif
	if (TJSSingleList_IsEmpty(self))
		return slim_false;
	if (in_pix == slim_pix_nil)
		in_pix = TJSSingleList_First(self);
	return TList_BeginVisit(&self->fContainer->fBase, in_pix, out_visit);
}

void *
TJSSingleList_VisitNext(TJSSingleList *self, TJSSingleListVisit *inout_visit)
{
	slim_pix pix;
	TJSSingleListItemHolder *holder;
	
	pix = inout_visit->fIndex;
	if (pix == self->fLast)
		return slim_nil;
	holder = (TJSSingleListItemHolder *)TListVisit_CurrentHolder(inout_visit);
	return TJSSingleList_VisitAt(self, holder->fNext, inout_visit);
}

/* Obj multi Visit */

slim_bool
TJSObject_BeginVisitN(TJSObjectList *in_list, TJSObject self, TJSListVisitN *out_visit)
{
	SLIM_ASSERT(!TListVisit_CurrentPix(&out_visit->fMain) &&
		!TListVisit_CurrentPix(&out_visit->fSub));

	out_visit->fPermanentObj = self;
	TListVisit_CurrentPix(&out_visit->fSub) = slim_pix_nil;
	return TJSObjectList_BeginVisit(in_list, self, &out_visit->fMain);
}

void
TJSObject_EndVisitN(TJSObjectList *in_list, TJSListVisitN *inout_visit)
{
	SLIM_ASSERT(TListVisit_CurrentPix(&inout_visit->fMain));

	TJSObjectList_EndVisit(in_list, &inout_visit->fMain);
	TListVisit_CurrentPix(&inout_visit->fMain) = slim_pix_nil;

	if (TListVisit_CurrentPix(&inout_visit->fSub)) {
		TJSObjectList_EndVisit(in_list, &inout_visit->fSub);
		TListVisit_CurrentPix(&inout_visit->fSub) = slim_pix_nil;
	}
	inout_visit->fPermanentObj = slim_nil;
}

iTJSObject *
TJSObject_VisitNAt(TJSObjectList *in_list, TJSObject self, TJSListVisitN *inout_visit)
{
	if (SLIM_MEMNODE_INSAMEPAGE((slim_int)TListVisit_CurrentPix(&inout_visit->fMain),
		(slim_int)self)) {
		return TJSObjectList_VisitAt(in_list, self, &inout_visit->fMain);
	} else {
		if (!TListVisit_CurrentPix(&inout_visit->fSub)) {
			SLIM_VERIFY(TJSObjectList_BeginVisit(in_list, self, &inout_visit->fSub));
		}
		return TJSObjectList_VisitAt(in_list, self, &inout_visit->fSub);
	}
}

void
iTJSBind_Delete(iTJSBind *iself)
{
	if (!iTJSBind_IsDeleted(iself)) {
		TJSValue_Delete(&iself->fValue);
		iself->fAttribute = JS_A_DELETED;
	}
}

void
iTJSBind_Remove(iTJSBind *iself)
{
	TFixedString_Delete(iself->fID);
	if (!iTJSBind_IsDeleted(iself)) {
		TJSValue_Delete(&iself->fValue);
		iself->fAttribute = JS_A_DELETED;
	}
}

void
iTJSBind_Swap(iTJSBind *self, iTJSBind *bind)
{
	slim_int a;
	TJSValue v;
	a = self->fAttribute;
	self->fAttribute = bind->fAttribute;
	bind->fAttribute = a;
	TJSValue_Move(&v, &self->fValue);
	TJSValue_Move(&self->fValue, &bind->fValue);
	TJSValue_Move(&bind->fValue, &v);
}

static slim_opaque
TJSBind_HashKey(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static slim_int
TJSBind_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
#if 1
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	return ((iTJSBind *)in_item_key)->fHash;
#else
	return (slim_int)((slim_int)((iTJSBind *)in_item_key)->fObject >> 6) ^
		TFixedString_Hash(((iTJSBind *)in_item_key)->fID);
#endif
#else
	return 0; /* for collision test */
#endif
}

static slim_int
TJSBind_ExtHash(slim_opaque in_ext_key)
{
	return TJSBind_ItemHash(slim_nil, in_ext_key);
}

static slim_bool
TJSBind_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	iTJSBind *item_key = (iTJSBind *)in_item_key;
	iTJSBind *ext_key = (iTJSBind *)in_ext_key;
	TJSClass *classe = (TJSClass*)in_key_coll;

	if (item_key->fObject == ext_key->fObject && TFixedString_EqualFS(item_key->fID, ext_key->fID)) {
		if (classe->fBindFindProc) {
			(*classe->fBindFindProc)(item_key, classe->fBindFindArg);
			classe->fBindFindProc = slim_nil;
			iTJSBind_ShallowCopy(ext_key, item_key);
		}
		return slim_true;
	} else {
		return slim_false;
	}
}

static void *
TJSBind_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TJSBindListContainer_LocateItem((TJSBindListContainer*)in_item_coll,
		(slim_pix)in_item);
}

static void
TJSBind_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TJSBindListContainer_UnlocateItem((TJSBindListContainer*)in_item_coll,
		(slim_pix)in_item);
}

slim_bool
TJSObjectSet_Initialize(TJSClass *self)
{
	if (!TMultiTableHash_Initialize(&self->fHash, JS_HASH_TABLE_MAX_LEVEL, JS_OBJECTSET_HASH_SIZE, SLIM_OFFSETOF(iTJSBind, fHashNext),
		(slim_opaque)&self->fBindContainer, (slim_opaque)self, TJSBind_HashKey, TJSBind_ItemHash,
		TJSBind_ExtHash, TJSBind_HashEqual, 
		TJSBind_HashLock, TJSBind_HashUnlock, &self->fTableNode[0])) {
		/* memory error */
		return slim_false;
	}
	self->fItems = 0;
	self->fRemain = JS_OBJECT_INITIAL_NUM;
	self->fMark.fLength = 0;
	self->fBindFindProc = slim_nil;
	self->fBindFindArg = slim_nil;
#ifdef SLIM_CONFIG_JS_DEBUG
	self->fPrintfProc = slim_nil;
	self->fDebugProc = slim_nil;
#endif
	TJSBindCache_Initialize(self);

	TListVisit_CurrentPix(&self->fObjVisit.fMain) = slim_pix_nil;
	TListVisit_CurrentPix(&self->fObjVisit.fSub) = slim_pix_nil;
	self->fObjVisit.fPermanentObj = slim_nil;

	if (TJSObjectList_Initialize(&self->fObjList)) {
		if (TJSBindListContainer_Initialize(&self->fBindContainer)) {
			if (TJSMarkArray_Initialize(&self->fMark))
				return slim_true;
			TJSBindListContainer_Finalize(&self->fBindContainer);
		}
		TJSObjectList_Finalize(&self->fObjList);
	}
	return slim_false;
}

void
TJSObjectSet_Finalize(TJSClass *self)
{
	TJSObjectList_Finalize(&self->fObjList);
	TJSBindListContainer_Finalize(&self->fBindContainer);
	TJSMarkArray_Finalize(&self->fMark);
	TJSBindCache_Finalize(self);
	TMultiTableHash_Finalize(&self->fHash);
}

void
TJSObjectSet_MakeEmpty(TJSClass *self)
{
	TJSObject obj, prev;

	obj = TJSObjectList_Last(&self->fObjList);
	while(obj) {
		prev = TJSObjectList_Prev(&self->fObjList, obj);
		TJSObject_InvokeFinalize(self, obj);
		obj = prev;
	}
	self->fRemain = JS_OBJECT_INITIAL_NUM;
#ifdef SLIM_CONFIG_DEBUG_MULTITABLE_HASH_DISTRIBUTION
	TMultiTableHash_DebugInitDistribution(&self->fHash);
#endif
}

/* Native Object */

TJSObject
TJSObjectSet_AppendObject(TJSClass *in_class, TJSContext in_cnt, slim_int in_gen)
{
	iTJSObject iobj;
	iTJSBind ibind;
	slim_bool b;

	if (in_class->fItems >= TJSMarkArray_Length(&in_class->fMark)) {
		SLIM_ASSERT(in_class->fItems == TJSMarkArray_Length(&in_class->fMark));
		if (TJSMarkArray_Append(&in_class->fMark, slim_nil) == -1)
			goto memory_error;
	}
#ifdef SLIM_CONFIG_USE_HOOK_FOR_JSGC
	if (in_class->fNotifyBeforeAllocObjectProc) {
		b = (*in_class->fNotifyBeforeAllocObjectProc)(in_class, in_cnt);
	} else {
		b = in_class->fItems > JS_OBJECT_GCSTART_NUM(in_class->fRemain);
		if (b) {
			JSGC_CollectYoung(in_class);
		}
	}
#else
	b = in_class->fItems > JS_OBJECT_GCSTART_NUM(in_class->fRemain);
	if (b) {
		JSGC_CollectYoung(in_class);
	}
#endif
	SLIM_ASSERT((in_gen & ~JS_OBJ_WRAPPER) == SLIM_JSGC_GEN_TEMPORARY || (in_gen & ~JS_OBJ_WRAPPER) == SLIM_JSGC_GEN_PERMANENT);

	TJSValue_SetUndefined(&iobj.fValue);
	iobj.fPrototype = slim_nil;
	iobj.fScope = slim_nil;
	iobj.fClass = slim_nil;
	iobj.fGCLockCount = 1;
	iobj.fGen = (slim_short)(in_gen & ~JS_OBJ_WRAPPER);
	iobj.fYoung = SLIM_JSGC_GEN_MAX;
	iobj.fUserData1 = 0;
	iobj.fColor = SLIM_JSGC_COLOR_WHITE;
	iobj.fObjectFlag = SLIM_JSOBJECT_FLAG_NONE;
	if (in_gen & JS_OBJ_WRAPPER) {
		iobj.fObjectFlag |= SLIM_JSOBJECT_FLAG_WRAPPER;
	}
#ifdef SLIM_CONFIG_DEBUG
	iobj.fDebugObjectName = slim_nil;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
	iobj.hbbtvwindowpix = slim_pix_nil;
#endif

	/* append a dummy bind */
	ibind.fID = slim_nil;
	ibind.fAttribute = JS_A_NORMAL;
	TJSValue_SetUndefined(&ibind.fValue);
	ibind.fObject = slim_nil;
	if (!TJSBindList_Initialize(&iobj.fBindList, &in_class->fBindContainer))
		goto memory_error;

	/* append object */
	ibind.fObject = TJSObjectList_Append(&in_class->fObjList, &iobj);
#ifndef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
	if (!ibind.fObject 
		&& !b
	) {
		JSGC_CollectYoung(in_class);
		ibind.fObject = TJSObjectList_Append(&in_class->fObjList, &iobj);
	}
#endif
	if (!ibind.fObject) {
		TJSBindList_Finalize(&iobj.fBindList);
		goto memory_error;
	}

	in_class->fItems++;
	JSDebug_NotifyObject(in_class, ibind.fObject, SLIM_T("new"));
	return ibind.fObject;

memory_error:
	return slim_nil;
}

void
TJSObjectSet_RemoveObject(TJSClass *in_class, TJSObject in_obj)
{
	TListVisit visit;
	iTJSObject *iobj;
	iTJSBind *ibind;

	SLIM_ASSERT(in_obj != slim_nil);
	SLIM_ASSERT((TJSObject)TListVisit_CurrentPix(&in_class->fObjVisit.fMain) != in_obj);
	SLIM_ASSERT((TJSObject)TListVisit_CurrentPix(&in_class->fObjVisit.fSub) != in_obj);
	SLIM_ASSERT(in_class->fObjVisit.fPermanentObj != in_obj);

	iobj = TJSObject_Locate(in_class, in_obj);
	SLIM_ASSERT(iobj->fGCLockCount == 0);
#ifdef SLIM_CONFIG_JS_DEBUG
	if (iobj->fGCLockCount != 0) {
		SLIM_JS_DP(in_class, ("RemoveObject: %d locked", in_obj));
	}
#endif
	if (iTJSObject_CheckUseHash(iobj)) {
		SLIM_ASSERT(TJSBindList_IsEmpty(&iobj->fBindList));
	} else {
		TJSBindCache_CleanObject(in_class, in_obj);
		if (TJSBindList_BeginVisit(&iobj->fBindList, slim_pix_nil, &visit)) {
			ibind = TJSBindList_VisitFirst(&iobj->fBindList, &visit);
			while (ibind) {
				TMultiTableHash_Remove(&in_class->fHash, (slim_opaque)TListVisit_CurrentPix(&visit));
				iTJSBind_Remove(ibind);
				ibind = TJSBindList_VisitNext(&iobj->fBindList, &visit);
			}
			TJSBindList_EndVisit(&iobj->fBindList, &visit);
		}
	}
	TJSBindList_Finalize(&iobj->fBindList);

	if (iobj->fScope)
		TJSScope_Delete(iobj->fScope);
#ifdef SLIM_CONFIG_DEBUG
	if (iobj->fDebugObjectName)
		TFixedString_Delete(iobj->fDebugObjectName);
#endif
	TJSObject_Unlocate(in_class, in_obj);

	TJSObjectList_Remove(&in_class->fObjList, in_obj);
	in_class->fItems--;
	JSDebug_NotifyObject(in_class, in_obj, SLIM_T("finalize"));
}

slim_pix
TJSObject_AppendBind(TJSClass *in_class, TJSObject in_obj, iTJSBind *in_bind)
{
	slim_pix pix;
	iTJSObject *iobj;

	in_bind->fObject = in_obj;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	in_bind->fHash = (slim_int)(((slim_int)in_bind->fObject) >> 6) ^ TFixedString_Hash(in_bind->fID);
#endif
	iobj = TJSObject_Lock(in_class, in_obj);
	pix = TJSBindList_Append(&iobj->fBindList, in_bind);
	if (pix != slim_pix_nil) {
		if (!TMultiTableHash_Insert(&in_class->fHash, (slim_opaque)pix, (void *)in_bind,
			(*in_class->fHash.fItemHashProc)(slim_nil, (slim_opaque)in_bind))) {
			/* TJSBindList_Remove(&iobj->fBindList, pix); */
			TJSObject_Unlock(in_class, in_obj);
			TJSBindCache_CleanBind(in_class, in_obj, in_bind->fID);
			return slim_pix_nil;
		}
		TJSBindList_SetItem(&iobj->fBindList, pix, in_bind);
#ifdef SLIM_CONFIG_DEBUG
		if (TJSValue_IsObj(&in_bind->fValue)) {
			TJSObject obj2;
			iTJSObject *iobj2;
			TFixedString name;
			obj2 = TJSValue_Obj(&in_bind->fValue);
			iobj2 = TJSObject_Locate(in_class, obj2);
			if (iobj2->fClass->fID == SLIM_OBJCLASS_JS_FUNCTION && iobj2->fDebugObjectName == slim_nil) {
				TJSObject_Unlocate(in_class, obj2);
				name = FixedString_NewFS(in_bind->fID);
				iobj2 = TJSObject_Locate(in_class, obj2);
				iobj2->fDebugObjectName = name;
			}
			TJSObject_Unlocate(in_class, obj2);
		}
#endif
	}
	TJSObject_Unlock(in_class, in_obj);
	TJSBindCache_CleanBind(in_class, in_obj, in_bind->fID);
	return pix;
}

slim_pix
TJSObject_FindBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id)
{
	iTJSBind entry;
	slim_int hash;
	in_class->fBindFindProc = slim_nil;

	entry.fObject = in_obj;
	entry.fID = in_id;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	entry.fHash = (slim_int)(((slim_int)in_obj) >> 6) ^ TFixedString_Hash(in_id);
#endif
	return (slim_pix)TMultiTableHash_Find(&in_class->fHash, (slim_opaque)&entry, &hash);
}

slim_pix
TJSObject_ReadBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id,
				   js_ibind_find_proc in_proc, slim_opaque in_arg)
{
	iTJSBind entry;
	TJSBindHit *hit_table;
	TJSBindMiss *miss_table;
	slim_pix pix;
	TFixedString prop;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	slim_int hash;

	hash = (((slim_int)in_obj >> 6) ^ TFixedString_Hash(in_id));
	hit_table = &in_class->fBindHitTable[hash & (JS_BIND_HIT_TABLE_SIZE - 1)];
#else

	hit_table = TJSBindHit_Entry(in_class, in_obj, in_id);
#endif
	if (hit_table->fiBind.fObject == in_obj && TFixedString_EqualFS(hit_table->fiBind.fID, in_id)) {
		SLIM_ASSERT(hit_table->fBind);
		(*in_proc)(&hit_table->fiBind, in_arg);
		return hit_table->fBind;
	}

#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	miss_table = &in_class->fBindMissTable[hash & (JS_BIND_MISS_TABLE_SIZE - 1)];
#else
	miss_table = TJSBindMiss_Entry(in_class, in_obj, in_id);
#endif
	if (miss_table->fObject == in_obj && TFixedString_EqualFS(miss_table->fID, in_id)) {
		return slim_pix_nil;
	}

	in_class->fBindFindProc = in_proc;
	in_class->fBindFindArg = in_arg;

	entry.fObject = in_obj;
	entry.fID = in_id;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	entry.fHash = hash;
#endif
	pix = (slim_pix)TMultiTableHash_Find(&in_class->fHash, (slim_opaque)&entry, slim_nil);
	if (pix) {
		hit_table->fiBind = entry;
		hit_table->fBind = pix;
	} else {
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_id != slim_nil);
#endif
		prop = FixedString_NewFS(in_id);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (miss_table->fObject)
			TFixedString_Delete(miss_table->fID);
		miss_table->fObject = in_obj;
		miss_table->fID = prop;
#else
		if (prop) {
			if (miss_table->fObject)
				TFixedString_Delete(miss_table->fID);
			miss_table->fObject = in_obj;
			miss_table->fID = prop;
		}
#endif
	}
	return pix;
}

slim_pix
TJSObject_WriteBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id, js_ibind_find_proc in_proc,
				   slim_opaque in_arg)
{
	iTJSBind entry;
	TJSBindHit *hit_table;
	slim_pix pix;

	in_class->fBindFindProc = in_proc;
	in_class->fBindFindArg = in_arg;

	entry.fObject = in_obj;
	entry.fID = in_id;
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
	entry.fHash = (slim_int)(((slim_int)in_obj) >> 6) ^ TFixedString_Hash(in_id);
#endif
	pix = (slim_pix)TMultiTableHash_Find(&in_class->fHash, (slim_opaque)&entry, slim_nil);
	if (pix) {
#ifdef SLIM_CONFIG_JSBIND_KEEPHASH
		hit_table = &in_class->fBindHitTable[entry.fHash & (JS_BIND_HIT_TABLE_SIZE - 1)];
#else
		hit_table = TJSBindHit_Entry(in_class, in_obj, in_id);
#endif
		if (hit_table->fiBind.fObject == in_obj && TFixedString_EqualFS(hit_table->fiBind.fID, in_id)) {
			hit_table->fiBind = entry;
			hit_table->fBind = pix;
		}
	}
	return pix;
}

slim_int
TJSObject_GCUse(TJSClass *in_class, TJSObject in_obj, slim_int in_c)
{
	iTJSObject *iobj;

	if (!in_obj)
		return -1;
	JSDebug_NotifyObject(in_class, in_obj, (in_c > 0) ? SLIM_T("gc lock") : SLIM_T("gc unlock"));
	iobj = TJSObject_Locate(in_class, in_obj);
	iobj->fGCLockCount += in_c;
	SLIM_ASSERT(iobj->fGCLockCount >= 0);
	in_c = iobj->fGCLockCount;
	TJSObject_Unlocate(in_class, in_obj);
	return in_c;
}

void
TJSObject_SetValue(TJSClass *in_class, TJSObject self, TJSValue *in_v)
{
	iTJSObject *iself;

	SLIM_ASSERT(self != slim_nil);
	iself = TJSObject_Locate(in_class, self);
	iself->fValue = *in_v;
	if (TJSValue_IsObj(in_v))
		iTJSObject_WriteBarrier(in_class, self, iself, TJSValue_Obj(in_v));
	TJSObject_Unlocate(in_class, self);
}

void
TJSObject_Value(TJSClass *in_class, TJSObject self, TJSValue *out_v)
{
	SLIM_ASSERT(self != slim_nil);
	*out_v = TJSObject_Locate(in_class, self)->fValue;
	TJSObject_Unlocate(in_class, self);
}

void
TJSObject_SetPrototype(TJSClass *in_class, TJSObject self, TJSObject in_proto)
{
	iTJSObject *iself;
	iself = TJSObject_Locate(in_class, self);
	iself->fPrototype = in_proto;
	if (in_proto)
		iTJSObject_WriteBarrier(in_class, self, iself, in_proto);
	TJSObject_Unlocate(in_class, self);
}

TJSObject
TJSObject_Prototype(TJSClass *in_class, TJSObject self)
{
	TJSObject proto;
	SLIM_ASSERT(self != slim_nil);
	proto = iTJSObject_Prototype(TJSObject_Locate(in_class, self));
	TJSObject_Unlocate(in_class, self);
	SLIM_ASSERT(self != proto);
	return proto;
}

void
TJSObject_SetClass(TJSClass *in_class, TJSObject self, TJSObjectClass *in_obj_class)
{
	SLIM_ASSERT(self != slim_nil && in_class != slim_nil);
	TJSObject_Locate(in_class, self)->fClass = in_obj_class;
	TJSObject_Unlocate(in_class, self);
}

TJSObjectClass *
TJSObject_Class(TJSClass *in_class, TJSObject self)
{
	TJSObjectClass *obj_class;

	SLIM_ASSERT(self != slim_nil);
	obj_class = iTJSObject_Class(TJSObject_Locate(in_class, self));
	TJSObject_Unlocate(in_class, self);
	SLIM_ASSERT(obj_class != slim_nil);
	return obj_class;
}

void
TJSObject_SetScope(TJSClass *in_class, TJSObject self, TJSScope in_scope)
{
	iTJSObject *iself;
	TJSObject head;
	TJSScope tail;

	iself = TJSObject_Locate(in_class, self);
	iself->fScope = in_scope;

	while(in_scope) {
		TJSScope_HT(in_scope, &head, &tail);
		iTJSObject_WriteBarrier(in_class, self, iself, head);
		in_scope = tail;
	}
	TJSObject_Unlocate(in_class, self);
}

TJSScope
TJSObject_Scope(TJSClass *in_class, TJSObject self)
{
	TJSScope scope;

	scope = TJSObject_Locate(in_class, self)->fScope;
	TJSObject_Unlocate(in_class, self);
	return scope;
}

void
TJSObject_SetColor(TJSClass *in_class, TJSObject in_obj, slim_int in_color)
{ 
	iTJSObject_SetColor(TJSObject_Locate(in_class, in_obj), in_color);
	TJSObject_Unlocate(in_class, in_obj);
}

slim_int
TJSObject_Color(TJSClass *in_class, TJSObject in_obj)
{
	slim_int c;
	c = TJSObject_Locate(in_class, in_obj)->fColor;
	TJSObject_Unlocate(in_class, in_obj);
	return c;
}

void
TJSObject_OrFlag(TJSClass *in_class, TJSObject in_obj, slim_int in_flag)
{
	iTJSObject *iobj;
	iobj = TJSObject_Locate(in_class, in_obj);
	iobj->fObjectFlag = (slim_char)(iobj->fObjectFlag | in_flag);
	TJSObject_Unlocate(in_class, in_obj);
}

void
iTJSObject_WriteBarrier(TJSClass *in_class, TJSObject self, iTJSObject *iself, TJSObject in_obj)
{
	iTJSObject *iobj;

	iobj = TJSObject_Locate(in_class, in_obj);
	if (iself->fYoung > iobj->fGen) {
		iself->fYoung = iobj->fGen;
		JSDebug_NotifyObject(in_class, self, SLIM_T("write barrier parent"));
		JSDebug_NotifyObject(in_class, in_obj, SLIM_T("write barrier child"));
	}
	iobj->fObjectFlag |= SLIM_JSOBJECT_FLAG_REFERED;
	TJSObject_Unlocate(in_class, in_obj);
}

void
TJSObject_WriteBarrier(TJSClass *in_class, TJSObject self, TJSObject in_obj)
{
	iTJSObject_WriteBarrier(in_class, self, TJSObject_Locate(in_class, self), in_obj);
	TJSObject_Unlocate(in_class, self);
}

TJSString
TJSObject_MakeString(TJSClass *in_class, TJSObject in_obj)
{
	TJSValue v;
	TJSValue_SetObj(&v, in_class, in_obj);
	return TJSValue_MakeString(&v);
}
