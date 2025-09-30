/*
	jsgc.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

struct TJSGC_ {
	TJSClass *fClass;
	TListVisit fObjectVisit;
	TArrayVisit fMarkVisit;
	slim_int fGen;	/* generation */
};
typedef struct TJSGC_ TJSGC;

#define TJSGC_CurrentObject(self) ((TJSObject)TListVisit_CurrentPix(&(self)->fObjectVisit))
#define iTJSObject_IsWhite(iself) ((iself)->fColor == SLIM_JSGC_COLOR_WHITE)
#define TJSObject_IsWhite(classe, self) (TJSObject_Color((classe),(self)) == SLIM_JSGC_COLOR_WHITE)

static slim_bool
TJSGC_Initialize(TJSGC *self, TJSClass *in_class)
{
	self->fClass = in_class;
	if (!TJSObjectList_BeginVisit(&in_class->fObjList, js_obj_nil, &self->fObjectVisit))
		return slim_false;
	if (TJSMarkArray_BeginVisit(&in_class->fMark, 0, &self->fMarkVisit) <= 0) {
		TJSObjectList_EndVisit(&in_class->fObjList, &self->fObjectVisit);
		return slim_false;
	}
	return slim_true;
}

static void
TJSGC_Finalize(TJSGC *self)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
	TJSClass *classe = self->fClass;
#endif
#else
	TJSClass *classe = self->fClass;
#endif
	TJSMarkArray_EndVisit(&classe->fMark, &self->fMarkVisit);
	TJSObjectList_EndVisit(&classe->fObjList, &self->fObjectVisit);
}

/*
	This function push an object into a stack.
	It must not occur errors. 
*/

static void
TJSMarkStack_Push(TJSGC *in_gc, TJSObject in_obj)
{
	SLIM_ASSERT(TJSMarkArray_Length(&in_gc->fClass->fMark) >
		TJSMarkStack_Length(&in_gc->fClass->fMark));
	*TJSMarkArray_VisitAt(&in_gc->fClass->fMark, in_gc->fClass->fMark.fLength++,
		&in_gc->fMarkVisit) = in_obj;
}

static TJSObject
TJSMarkStack_Pop(TJSGC *in_gc)
{
	if (TJSMarkStack_Length(&in_gc->fClass->fMark) > 0) {
		return *TJSMarkArray_VisitAt(&in_gc->fClass->fMark, --in_gc->fClass->fMark.fLength,
			&in_gc->fMarkVisit);
	}
	return js_obj_nil;
}

static void
TJSGC_SetObjectWhite(TJSGC *self, TJSObject in_obj, iTJSObject *in_iobj)
{
	JSDebug_NotifyObject(self->fClass, in_obj, SLIM_T("gc set white"));
	iTJSObject_SetColor(in_iobj, SLIM_JSGC_COLOR_WHITE);
}

static void
TJSGC_SetObjectGray(TJSGC *self, TJSObject in_obj, iTJSObject *in_iobj)
{
	JSDebug_NotifyObject(self->fClass, in_obj, SLIM_T("gc set gray"));
	iTJSObject_SetColor(in_iobj, SLIM_JSGC_COLOR_GRAY);
	TJSMarkStack_Push(self, in_obj);
}

static void
TJSGC_SetObjectBlack(TJSGC *self, TJSObject in_obj, iTJSObject *in_iobj)
{
	JSDebug_NotifyObject(self->fClass, in_obj, SLIM_T("gc set black"));
	iTJSObject_SetColor(in_iobj, SLIM_JSGC_COLOR_BLACK);
}

static void
TJSGC_SetValueGray(TJSGC *self, TJSValue *in_v)
{
	TJSObject obj;
	iTJSObject *iobj;

	switch (in_v->uBase.fType) {
	case JS_PRM_OBJECT:
		obj = TJSValue_Obj(in_v);
		iobj = TJSObject_Locate(self->fClass, obj);
		if (iTJSObject_IsWhite(iobj))
			TJSGC_SetObjectGray(self, obj, iobj);
		TJSObject_Unlocate(self->fClass, obj);
		break;
	case JS_PRM_DELAYOBJECT:
		obj = in_v->uDelayObject.fContextObject;
		iobj = TJSObject_Locate(self->fClass, obj);
		if (iTJSObject_IsWhite(iobj))
			TJSGC_SetObjectGray(self, obj, iobj);
		TJSObject_Unlocate(self->fClass, obj);
		break;
	case JS_PRM_GETTERSETTER:
		obj = in_v->uGetterSetter.fGetter;
		if (obj) {
			iobj = TJSObject_Locate(self->fClass, obj);
			if (iTJSObject_IsWhite(iobj))
				TJSGC_SetObjectGray(self, obj, iobj);
			TJSObject_Unlocate(self->fClass, obj);
		}
		obj = in_v->uGetterSetter.fSetter;
		if (obj) {
			iobj = TJSObject_Locate(self->fClass, obj);
			if (iTJSObject_IsWhite(iobj))
				TJSGC_SetObjectGray(self, obj, iobj);
			TJSObject_Unlocate(self->fClass, obj);
		}
		break;
	default:
		break;
	}
}

static void
TJSGC_SetThreadGray(TJSGC *self, TJSThread in_thrd)
{
	slim_int i, len;
	TJSRegContainerArray container;
	TJSRegArray *reg;
	TJSValue *value;
	iTJSThread *ithread;
	TJSObject obj;

	ithread = TJSThread_Locate(in_thrd);
	for(i = 0; i < JSTHREAD_STRINGPOOL_MAX; i++) {
		obj = ithread->fJSStringObjectPool[i].fJSStringObject;
		if (obj) {
			TJSObject_SetGCGray(self->fClass, obj);
		}
	}
	TJSThread_Unlocate(in_thrd);

	if (TJSThread_IsEmpty(in_thrd))
		return;

	container = TJSThread_RegContainer(in_thrd);
	i = TJSRegContainerArray_BaseIndex(container);
	/* the top of the stack */
	reg = TJSThread_LockReg(in_thrd);
	len = reg->fBase.fEndIndex;
	TJSThread_UnlockReg(in_thrd);
	value = TJSRegContainerArray_LocateBufferX(container);
	for(; i < len; i++)
		TJSGC_SetValueGray(self, &value[i]);
	TJSRegContainerArray_UnlocateBufferX(container);
}

static void
TJSGC_ClearMark(TJSGC *self)
{
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_int old_w, old_b, old_g;
#endif
	slim_int gen;
	TJSThread thrd;
	iTJSObject *iobj;
	TJSObject obj;
	js_method_gc_count count_proc;

	SLIM_ASSERT(TJSMarkStack_Length(&self->fClass->fMark) == 0);
#ifdef SLIM_CONFIG_JS_DEBUG
	old_w = old_b = old_g = 0;
#endif
	gen = self->fGen;

	iobj = TJSObjectList_VisitFirst(&self->fClass->fObjList, &self->fObjectVisit);
	while(iobj) {
		obj = TJSGC_CurrentObject(self);
		if (iobj->fGen > gen) {
			if (iobj->fYoung > gen) {
				TJSGC_SetObjectBlack(self, obj, iobj);
				SLIM_JS_D(old_b++)
			} else {
				TJSGC_SetObjectGray(self, obj, iobj);
				SLIM_JS_D(old_g++)
			}
		} else {
			if (iobj->fGCLockCount == 0) {
				count_proc = iobj->fClass->fGCCount;
				if (!count_proc || (*count_proc)(self->fClass, obj) == 0) {
					TJSGC_SetObjectWhite(self, obj, iobj);
					SLIM_JS_D(old_w++)
				}
				else {
					TJSGC_SetObjectGray(self, obj, iobj);
					SLIM_JS_D(old_g++)
				}
			} else {
				TJSGC_SetObjectGray(self, obj, iobj);
				SLIM_JS_D(old_g++)
			}
		}
		iobj = TJSObjectList_VisitNext(&self->fClass->fObjList, &self->fObjectVisit);
	}

	SLIM_JS_DP(self->fClass, ("white / gray / black = %d / %d / %d", old_w, old_g, old_b));

	thrd = TJSThread_First(self->fClass);
	while(thrd != slim_nil) {
		TJSGC_SetThreadGray(self, thrd);
		thrd = TJSThread_Next(self->fClass, thrd);
	}
}

static void
JSGC_Mark(TJSGC *self)
{
	TListVisit bind_visit;
	iTJSBind *ibind;
	TJSObject obj;
	iTJSObject *iobj, *iproto;
	TJSScope scope, next_scope;
	js_method_gc_mark mark_proc;

	while((obj = TJSMarkStack_Pop(self)) != js_obj_nil) {
		iobj = TJSObjectList_VisitAt(&self->fClass->fObjList, obj, &self->fObjectVisit);

		/* bind list */
		if (TJSBindList_BeginVisit(&iobj->fBindList, slim_pix_nil, &bind_visit)) {
			ibind = TJSBindList_VisitFirst(&iobj->fBindList, &bind_visit);
			while(ibind) {
				if (!iTJSBind_IsDeleted(ibind))
					TJSGC_SetValueGray(self, &ibind->fValue);
				ibind = TJSBindList_VisitNext(&iobj->fBindList, &bind_visit);
			}
			TJSBindList_EndVisit(&iobj->fBindList, &bind_visit);
		}

		/* prototype */
		if (iobj->fPrototype) {
			iproto = TJSObject_Locate(self->fClass, iobj->fPrototype);
			if (iTJSObject_IsWhite(iproto))
				TJSGC_SetObjectGray(self, iobj->fPrototype, iproto);
			TJSObject_Unlocate(self->fClass, iobj->fPrototype);
		}
		/* class specific */
		mark_proc = iobj->fClass->fGCMark;
		if (mark_proc)
			(*mark_proc)(self->fClass, obj);
		/* scope chain */
		scope = iTJSObject_Scope(iobj);
		while(scope) {
			TJSScope_HT(scope, &obj, &next_scope);
			iobj = TJSObjectList_VisitAt(&self->fClass->fObjList, obj, &self->fObjectVisit);
			if (iTJSObject_IsWhite(iobj))
				TJSGC_SetObjectGray(self, TJSGC_CurrentObject(self), iobj);
			scope = next_scope;
		}

		JSDebug_NotifyObject(self->fClass, obj, SLIM_T("gc mark black"));
	}
}

static slim_int
TJSGC_Sweep(TJSGC *self, slim_int in_gen, slim_bool * out_timeout)
{
	slim_int c;
	TJSObject obj, prev;
	TJSClass *classe = self->fClass;
	slim_int time_out;

	c = 0;

	if (classe->fGCSweepMaxTime >= 0 && (classe->fFlag & JSCLASS_FLAG_GC_ON_DOC_PROG
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
		|| classe->fFlag & JSCLASS_FLAG_GC_RECOVER_MEMORY_CRISIS
#endif
	))
		time_out = slimGetTickCount() + classe->fGCSweepMaxTime;
	else
		time_out = -1;
	
	obj = TJSObjectList_Last(&classe->fObjList);
	while(obj) {
		prev = TJSObjectList_Prev(&classe->fObjList, obj);
		if (TJSObject_IsWhite(classe, obj)) {
			c++;
			TJSObject_InvokeFinalize(classe, obj);
		}

		if (time_out != -1 && c > 0 && slimGetTickCount() - time_out > 0) {
			*out_timeout = slim_true;
			SLIM_JS_DP(classe, ("sweep time-out"));
			return c;
		}
		obj = prev;
	}

	*out_timeout = slim_false;
	return c;
}

void
JSGC_Collect(TJSClass *in_class, slim_int in_hint)
{
	slim_int gen, c, min_gen, max_gen;
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_int obj, bind, t, t0, t1, t2, t3;
#endif
	TJSGC gc;
	TJSObject prmt_obj;
	slim_bool time_out;

	in_class->fFlag &= ~JSCLASS_FLAG_REQUEST_GC;
	prmt_obj = in_class->fObjVisit.fPermanentObj;
	if (prmt_obj) {
		TJSObject_EndVisitN(&in_class->fObjList, &in_class->fObjVisit);
		in_class->fObjVisit.fPermanentObj = prmt_obj; /* for debug */
	}

	switch(in_hint) {
	default:
		SLIM_ASSERT(slim_false);
	case SLIM_JSGC_GEN_TEMPORARY:
		min_gen = SLIM_JSGC_GEN_TEMPORARY;
		max_gen = SLIM_JSGC_GEN_PERMANENT;
		break;
	case SLIM_JSGC_GEN_PERMANENT:
		min_gen = SLIM_JSGC_GEN_PERMANENT;
		max_gen = SLIM_JSGC_GEN_MAX;
		break;
	}

	SLIM_JS_D(obj = in_class->fItems)
	SLIM_JS_D(bind = TJSBindListContainer_Length(&in_class->fBindContainer))

	SLIM_JS_D(t = slimGetTickCount())
	for(gen = min_gen; gen < max_gen; gen++) {
		gc.fGen = gen;
		SLIM_JS_D(t0 = slimGetTickCount())
		if (!TJSGC_Initialize(&gc, in_class))
			break;

		TJSGC_ClearMark(&gc);
		SLIM_JS_D(t1 = slimGetTickCount())

		JSGC_Mark(&gc);
		TJSGC_Finalize(&gc);
		SLIM_JS_D(t2 = slimGetTickCount())

		c = TJSGC_Sweep(&gc, gen, &time_out);
		
		SLIM_JS_D(t3 = slimGetTickCount())
		SLIM_JS_DP(in_class, ("clear = %d ms, mark = %d ms, sweep = %d ms", t1 - t0, t2 - t1, t3 - t2));

		if (time_out ||c > 0) {
			break;
		}
	}

	SLIM_JS_D(t = slimGetTickCount() - t)
	SLIM_JS_DP(in_class, ("jsgc: %d ms, gen = %d, obj = %d -> %d, bind = %d -> %d", t,
		SLIM_JSGC_GEN_PERMANENT - gen,	obj, in_class->fItems, bind, TJSBindListContainer_Length(&in_class->fBindContainer)));
	in_class->fRemain = in_class->fItems;

	if (prmt_obj) {
		TJSObject_BeginVisitN(&in_class->fObjList, prmt_obj, &in_class->fObjVisit);
	}
}

void
TJSObject_SetGCGray(TJSClass *in_class, TJSObject in_obj)
{
	iTJSObject *iobj;
	iobj = TJSObject_Locate(in_class, in_obj);
	JSDebug_NotifyObject(in_class, in_obj, SLIM_T("gc set gray"));
	if (iTJSObject_IsWhite(iobj)) {
		iTJSObject_SetColor(iobj, SLIM_JSGC_COLOR_GRAY);
		TJSMarkArray_SetItem(&in_class->fMark, in_class->fMark.fLength++, in_obj);
	}
	TJSObject_Unlocate(in_class, in_obj);
}
#endif /* end !SLIM_CONFIG_LOOM */
