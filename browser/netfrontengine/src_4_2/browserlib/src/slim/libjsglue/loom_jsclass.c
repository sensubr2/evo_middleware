/*
	loom_jsclass.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#include <slim/libwww.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>

static void
JS_SetClassTables(TJSClass *in_class)
{
	slim_memset(&in_class->fJSObjectClass, 0, sizeof(TJSObjectClass));
	in_class->fJSObjectClass.fJSClass = in_class;
	slim_memset(&in_class->fJSObjectObjectClass, 0, sizeof(TJSObjectClass));
	in_class->fJSObjectObjectClass.fFinalize = TJSObjectObject_Finalize;
	in_class->fJSObjectObjectClass.fJSClass = in_class;
	slim_memset(&in_class->fJSCCodeObjectClass, 0, sizeof(TJSObjectClass));
	in_class->fJSCCodeObjectClass.fJSClass = in_class;
	slim_memset(&in_class->fJSDormantObjectClass, 0, sizeof(TJSObjectClass));
	in_class->fJSDormantObjectClass.fJSClass = in_class;
	slim_memset(&in_class->fJSContextObjectClass, 0, sizeof(TJSObjectClass));
	in_class->fJSContextObjectClass.fJSClass = in_class;
}

void
JS_Finalize(TJSClass *self)
{
#if defined(SLIM_CONFIG_MEMORY_DEBUG) && defined (SLIM_CONFIG_DEBUG)
	{
		iTJSObject *iobj;
		iobj = TJSGCRootList_First(&self->fGCRootList);
		while(iobj) {
			if (iobj->fGCLockCount != 0)
				SLIM_ASSERT(iobj->fGCLockCount == 0);
			iobj = TJSGCRootList_Next(&self->fGCRootList, iobj);
		}
	}
#endif /* defined(SLIM_CONFIG_MEMORY_DEBUG) && defined (SLIM_CONFIG_DEBUG) */
	TJSGCRootCellList_Finalize(&self->fGCRootList.fList);
	TJSObjectSet_Finalize(self);
	TJSBindContext_Delete(self->fBindContext);
	self->fBindContext = slim_nil;
	jsbFScriptEngine_Delete((jsbFScriptEngine *)self->fScriptEngine);
	self->fScriptEngine = slim_nil;
}

slim_bool
JS_Initialize(TJSClass *self, TI18NConverterClass *in_conv_class)
{
	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSCLASS);
	self->fScriptEngine = (TJSScriptEngine)jsbFScriptEngine_New();
	if (self->fScriptEngine == sii_nil) {
		SLIM_FROM_POP();
		return slim_false;
	}
	self->fI18NConverterClass = in_conv_class;
	self->fBindContext = slim_nil;
	self->fBindContext = JSBindContext_New(self);
	if (self->fBindContext == slim_nil) {
		jsbFScriptEngine_Delete((jsbFScriptEngine *)self->fScriptEngine);
		SLIM_FROM_POP();
		return slim_false;
	}

	JS_SetClassTables(self);

	self->fContextFirst = slim_nil;
	self->fUsedContext = 0;
	self->fThreadFirst = slim_nil;
	self->fProgressThread = slim_nil;
	self->fFlag = 0;
	self->fItems = 0;
	self->fRemain = 0;
	self->fUsedContext = 0;
	self->fFS_prototype = slim_nil;
	self->fExecutionTimeout = -1;
	self->fMaxStayTime = 1000;
	self->fPostTimeoutDialogProc = slim_nil;
	self->fZapTimeoutRelatedCommandsProc = slim_nil;
	self->fUserData = slim_nil;
	self->fGCHeartBeatPeriod = JS_DEFAULT_GC_HEART_BEAT;
	self->fNAllocatedBytes = 0;
	self->fGCHeadRoom = JS_DEFAULT_GC_HEAD_ROOM;
	self->fRequestGCTime = 0;
	self->fGCSweepMaxTime = 500;
	self->fGCRootList.fFirst = slim_nil;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	self->fDebugProc = slim_nil;
	self->fDebugProcArg = slim_nil;
#endif
	if (TJSObjectSet_Initialize(self)) {
		if (TJSGCRootCellList_Initialize(&self->fGCRootList.fList)) {
			SLIM_FROM_POP();
			return slim_true;
		}
		TJSObjectSet_Finalize(self);
	}
	TJSBindContext_Delete(self->fBindContext);
	self->fBindContext = slim_nil;
	jsbFScriptEngine_Delete((jsbFScriptEngine *)self->fScriptEngine);
	self->fScriptEngine = sii_nil;
	SLIM_FROM_POP();
	return slim_false;
}

void
JS_MakeEmpty(TJSClass *self)
{
	SLIM_ASSERT(self->fUsedContext <= 0);
	/*
	 * jsbFBindContext is deleted in TJSContext_Delete()
	 * when no jsbFHostContext refers the bind context.
	 * So, at this function,
	 * loom only asserts when jsbFBindContext exists.
	 */
	SLIM_ASSERT(!self->fBindContext);
}

slim_int
JS_Progress(TJSClass *self, slim_int in_max_staytime, slim_int in_thread_staytime) /* by svgdom */
{
	TJSThread thrd;
	slim_bool b, restart;
	slim_int n, limittime;
	slim_int result;
/*	slim_int tick = slimGetTickCount(); */
#ifdef SLIM_CONFIG_DOM
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_bool is_yield;
#endif
#endif

	if (in_thread_staytime < 0) {
		thrd = TJSThread_First(self);
		n = 0;
		while(thrd) {
			if (TJSThread_IsProgress(thrd) && !TJSThread_CheckMemoryError(thrd)) {
				n++;
			}
			thrd = TJSThread_Next(self, thrd);
		}
		if (n == 0)
			return SLIM_INT_MAX; /* idle */
		in_thread_staytime = in_max_staytime / n;
		if (in_thread_staytime == 0)
			in_thread_staytime = 1;
		SLIM_LOG_MSG(("Threads=%d, StayTime=%d", n, in_thread_staytime));
	}

	if (self->fProgressThread) {
		restart = slim_true;
		thrd = self->fProgressThread;
	} else {
		restart = slim_false;
		thrd = TJSThread_First(self);
	}
	b = slim_false;
	limittime = slimGetTickCount() + in_max_staytime;
	while(thrd) {
		if (TJSThread_IsProgress(thrd) && !TJSThread_CheckMemoryError(thrd)) {
			SLIM_LOG_FUNCENTER(TJSThread, Progress, thrd, ("stay=%d", in_thread_staytime));
			result = TJSThread_Progress(thrd, in_thread_staytime);
			SLIM_LOG_FUNCEXIT(("ret=%d", result));
/*			slim_int tick2 = slimGetTickCount(); */
			b |= (result == SLIM_E_WOULDBLOCK);
/*			SLIM_DPW(("[%x %d / %d]", thrd, in_thread_staytime, slimGetTickCount() - tick2)); */
		}
		thrd = TJSThread_Next(self, thrd);
#ifdef SLIM_CONFIG_DOM
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
		is_yield = slimIsYielding();
		if (is_yield) {
			SLIM_LOG_MSG(("Yielding... fProgressThread=%d", thrd));
			self->fProgressThread = thrd;
			break;
		}
#endif
#endif
		if (slimGetTickCount() - limittime > 0) {
			SLIM_LOG_MSG(("Timeup... fProgressThread=%d", thrd));
			self->fProgressThread = thrd;
			break;
		}
		if (restart && thrd == slim_nil) {
			thrd = TJSThread_First(self);
			restart = slim_false;
		}
		if (thrd == self->fProgressThread)
			break;
	}
/*	SLIM_DP(("[total = %d]", slimGetTickCount() - tick)); */
	return (b) ? 0 /* busy */ : SLIM_INT_MAX /* idle or iosleep */;
}

void
JS_SetGCPrefsByDefault(TJSClass *self)
{
	self->fGCHeartBeatPeriod = JS_DEFAULT_GC_HEART_BEAT; /* ugh!; */
	self->fGCHeadRoom = JS_DEFAULT_GC_HEAD_ROOM; /* ugh!; */
	self->fFlag &= ~JSCLASS_FLAG_GC_ON_DOC_PROG; /* ugh!; */
	self->fFlag |= JSCLASS_FLAG_REQUEST_GC; /* ugh!; */
}

void
JS_SetGCPrefsOnProg(TJSClass *self, slim_int in_period, slim_int in_headroom)
{
	self->fGCHeartBeatPeriod = in_period; /* ugh!; */
	self->fGCHeadRoom = in_headroom; /* ugh!; */
	self->fFlag |= JSCLASS_FLAG_GC_ON_DOC_PROG; /* ugh!; */
}

#ifdef SLIM_CONFIG_DEBUG
void
JS_SetUserData(TJSClass *self, slim_opaque in_userdata)
{
	self->fUserData = in_userdata;
}

slim_opaque
JS_UserData(TJSClass *self)
{
	return self->fUserData;
}

#ifdef SLIM_CONFIG_LOOM_DEBUG
void
JS_DebugProc(TJSClass *self, TJSDebugInfo *in_debug_info)
{
	if (self->fDebugProc == slim_nil) {
		return;
	}
	self->fDebugProc(self,self->fDebugProcArg, in_debug_info);
	
}

void
JS_SetDebugProc(TJSClass *self,slim_handle in_arg, JSClass_DebugProc in_debug_proc)
{
	self->fDebugProc = in_debug_proc;
	self->fDebugProcArg = in_arg;
}
#endif /* SLIM_CONFIG_LOOM_DEBUG */
#endif /* end SLIM_CONFIG_DEBUG */
/* JSGC */

struct TJSGC_ {
	TJSClass *fClass;
	TArrayVisit fMarkVisit;
};
typedef struct TJSGC_ TJSGC;

#define iTJSObject_IsWhite(iself) ((iself)->fColor == SLIM_JSGC_COLOR_WHITE)

static slim_bool
TJSGC_Initialize(TJSGC *self, TJSClass *in_class)
{
	self->fClass = in_class;
	if (TJSMarkArray_BeginVisit(&in_class->fMark, 0, &self->fMarkVisit) <= 0)
		return slim_false;
	return slim_true;
}

static void
TJSGC_Finalize(TJSGC *self)
{
	TJSClass *classe = self->fClass;

	TJSMarkArray_EndVisit(&classe->fMark, &self->fMarkVisit);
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
	SLIM_ASSERT(TJSObject_BelongsToTJSClassGC(in_obj));
	iTJSObject_SetColor(in_iobj, SLIM_JSGC_COLOR_WHITE);
}

/*
 * In Loom,
 * static void
 * TJSGC_SetObjectBlack(TJSGC *self, TJSObject in_obj, iTJSObject *in_iobj)
 * isn't called.
 */

static void
TJSGC_SetObjectGray(TJSGC *self, TJSObject in_obj, iTJSObject *in_iobj)
{
	SLIM_ASSERT(TJSObject_BelongsToTJSClassGC(in_obj));
	iTJSObject_SetColor(in_iobj, SLIM_JSGC_COLOR_GRAY);
	TJSMarkStack_Push(self, in_obj);
}

void
TJSObject_SetGCGray(TJSClass *in_class, TJSObject in_obj, jsFGlobalState *in_gs)
{
	iTJSObject *iobj;
	if (TJSObject_BelongsToTJSClassGC(in_obj)) {
		iobj = TJSObject_Locate(in_class, in_obj);
		if (iTJSObject_IsWhite(iobj)) {
			iTJSObject_SetColor(iobj, SLIM_JSGC_COLOR_GRAY);
			TJSMarkArray_SetItem(&in_class->fMark, in_class->fMark.fLength++, in_obj);
		}
		TJSObject_Unlocate(in_class, in_obj);
	} else {
		jsFCellObject_Mark(iTJSObject_CellObject(in_obj), jsFState_GCGEN_YOUNG);
	}
}

static void
TJSGC_ClearMark(TJSGC *self)
{
	iTJSObject *iobj;
	iTJSCell *cell;
	js_method_gc_count count_proc;

	SLIM_ASSERT(TJSMarkStack_Length(&self->fClass->fMark) == 0);

	iobj = TJSGCRootList_First(&self->fClass->fGCRootList);
	while(iobj) {
		cell = &(iTJSObject_CellObject(iobj)->b);
		if (!jsFCell_GetMarkFlag(cell))  {
			if (iobj->fGCLockCount == 0) {
				count_proc = iobj->fClass->fGCCount;
				if (!count_proc || (*count_proc)(self->fClass, iobj) == 0) {
					TJSGC_SetObjectWhite(self, iobj, iobj);
				}
				else {
					TJSGC_SetObjectGray(self, iobj, iobj);
				}
			} else {
				TJSGC_SetObjectGray(self, iobj, iobj);
			}
		} else {
			TJSGC_SetObjectGray(self, iobj, iobj);
		}
		iobj = TJSGCRootList_Next(&self->fClass->fGCRootList, iobj);
	}
}

static slim_bool
JSGC_RecheckColor(TJSGC *self)
{
	slim_bool found_new_obj = slim_false;
	iTJSObject *iobj;
	iTJSCell *cell;

	SLIM_ASSERT(TJSMarkStack_Length(&self->fClass->fMark) == 0);

	iobj = TJSGCRootList_First(&self->fClass->fGCRootList);
	while(iobj) {
		cell = &(iTJSObject_CellObject(iobj)->b);
		if (jsFCell_GetMarkFlag(cell) && iTJSObject_IsWhite(iobj))  {
			TJSGC_SetObjectGray(self, iobj, iobj);
			found_new_obj = slim_true;
		}
		iobj = TJSGCRootList_Next(&self->fClass->fGCRootList, iobj);
	}
	return found_new_obj;
}

static void
JSGC_Mark(TJSGC *self, jsFGlobalState *in_gs)
{
	TJSObject obj;
	js_method_gc_mark mark_proc;

	while((obj = TJSMarkStack_Pop(self)) != js_obj_nil) {
		/* class specific */
		SLIM_ASSERT(TJSObject_BelongsToTJSClassGC(obj));
		mark_proc = obj->fClass->fGCMark;
		if (mark_proc)
			(*mark_proc)(self->fClass, obj, in_gs);
	}
}

static void
TJSGCRootCellList_MarkObject(TJSGCRootCellList *self, jsFGlobalState *in_gs)
{
	slim_pix pix;
	TListVisit visit;
	iTJSGCRootItem *cur;
	slim_int length, i;

	if (!TJSGCRootCellList_IsEmpty(self)) {
		pix = TSpecList_First(self);
		if (!TJSGCRootCellList_BeginVisit(self, pix, &visit))
			return;
		cur = TJSGCRootCellList_VisitFirst(self, &visit);
		length = TJSGCRootCellList_Length(self);
		for (i = 0; i < length; i++) {
			SLIM_ASSERT(cur->fCell);
			jsFCell_Mark(cur->fCell, jsFState_GCGEN_YOUNG);
			if (i < (length - 1))
				cur = TJSGCRootCellList_VisitNext(self, &visit);
		}
		TJSGCRootCellList_EndVisit(self, &visit);
	}
}

static void
JSGC_MarkGCRootObject(TJSClass *self, jsbFThread *in_default_state)
{
	TJSObject o;
    jsFGlobalState *gs;

	gs = jsFState_GlobalState(in_default_state);

	o = TJSGCRootList_First(&self->fGCRootList);
	while (o) {
		if (!iTJSObject_IsWhite(o))
			jsFCellObject_Mark(iTJSObject_CellObject(o), jsFState_GCGEN_YOUNG);
		o = TJSGCRootList_Next(&self->fGCRootList, o);
	}
	TJSGCRootCellList_MarkObject(&self->fGCRootList.fList, gs);
}

#ifndef SLIM_CONFIG_LOOM_STOP_JSGC
slim_bool
JSGC_Collect(TJSClass *self, slim_int in_gen)
{
	TJSGC gc;
	jsbFBindContext *bind_context;
	jsbFThread *bind_state;
    jsFGlobalState *gs;
	slim_int allocated_after;

	bind_context = sii_reint_cast(jsbFBindContext *, self->fBindContext);
	SLIM_ASSERT(bind_context);
	bind_state = bind_context->fDefaultState;
	gs = jsFState_GlobalState(bind_state);

	if (jsFGlobalState_GCSuspended(gs))
		return slim_false;

	if (!TJSGC_Initialize(&gc, self))
		return slim_false;

	jsFGlobalState_Mark(gs);

	TJSGC_ClearMark(&gc);
	JSGC_Mark(&gc, gs);
	JSGC_MarkGCRootObject(self, bind_state);
	while (JSGC_RecheckColor(&gc)) {
		JSGC_Mark(&gc, gs);
		JSGC_MarkGCRootObject(self, bind_state);
	}

	jsFGlobalState_Sweep(gs);

	TJSGC_Finalize(&gc);

	allocated_after = gs->fNAllocatedBytes;
	self->fNAllocatedBytes = allocated_after;
	self->fRemain = gs->fNAllocatedItems;

	return slim_true;
}
#endif /* end !SLIM_CONFIG_LOOM_STOP_JSGC */

void
JSGC_SuspendGC(TJSClass *self)
{
	jsbFBindContext *bind_context;
	jsbFThread *bind_state;
    jsFGlobalState *gs;

	bind_context = sii_reint_cast(jsbFBindContext *, self->fBindContext);
	SLIM_ASSERT(bind_context);
	bind_state = bind_context->fDefaultState;
	gs = jsFState_GlobalState(bind_state);

	jsFGlobalState_SuspendGC(gs);
}

void
JSGC_ResumeGC(TJSClass *self)
{
	jsbFBindContext *bind_context;
	jsbFThread *bind_state;
    jsFGlobalState *gs;

	bind_context = sii_reint_cast(jsbFBindContext *, self->fBindContext);
	SLIM_ASSERT(bind_context);
	bind_state = bind_context->fDefaultState;
	gs = jsFState_GlobalState(bind_state);

	jsFGlobalState_ResumeGC(gs);
}

slim_bool
JSGC_ExceedGCHeadroom(TJSClass *self)
{
	jsbFBindContext *bind_context;
	jsbFThread *bind_state;
    jsFGlobalState *gs;

	bind_context = sii_reint_cast(jsbFBindContext *, self->fBindContext);
	if (bind_context == sii_nil)
		return slim_false;
	bind_state = bind_context->fDefaultState;
	gs = jsFState_GlobalState(bind_state);

	return (gs->fNAllocatedBytes > (self->fNAllocatedBytes + self->fGCHeadRoom));
}

/* TJSObjectSet */
void
TJSObjectSet_RemoveObject(TJSClass *self, TJSObject in_obj)
{
	SLIM_ASSERT(0);
}

/* Loom expansion */
TJSScriptEngine
JS_ScriptEngine(TJSClass *self)
{
	return self->fScriptEngine;
}

TJSBindContext
JS_BindContext(TJSClass *self)
{
	return self->fBindContext;
}

/* TJSGCRootList */
TJSObject
TJSGCRootList_Next(TJSGCRootList *self, TJSObject in_obj)
{
	TJSObject next;
	SLIM_ASSERT((self));
	SLIM_ASSERT((in_obj));
	next = in_obj->fNext;
	if (next == self->fFirst)
		next = slim_nil;
	return next;
}

TJSObject
TJSGCRootList_Prev(TJSGCRootList *self, TJSObject in_obj)
{
	TJSObject prev;
	SLIM_ASSERT((self));
	SLIM_ASSERT((in_obj));
	if (in_obj == self->fFirst)
		prev = slim_nil;
	else
		prev = in_obj->fPrev;
	return prev;
}

static void
TJSGCRootList_Unchain(TJSGCRootList *self, TJSObject in_obj)
{
	TJSObject prev, next;

	SLIM_ASSERT((self));
	SLIM_ASSERT((in_obj));
	if(!in_obj->fPrev)
		/* already unchained */
		return;

	if (in_obj == self->fFirst)
		self->fFirst = TJSGCRootList_Next(self, in_obj);
	prev = in_obj->fPrev;
	next = in_obj->fNext;
	prev->fNext = next;
	next->fPrev = prev;
	in_obj->fPrev = slim_nil;
}

void
TJSGCRootList_Remove(TJSGCRootList *self, TJSObject in_obj)
{
	if (TJSObject_IsChained(in_obj))
		TJSGCRootList_Unchain(self, in_obj);
}

#if 0 /* unused function */
TJSObject
TJSGCRootList_Last(TJSGCRootList *self)
{
	TJSObject obj;

	obj = TJSGCRootList_First(self);
	if (obj == slim_nil)
		return slim_nil;
	return obj->fPrev;
}
#endif

void
TJSGCRootList_ChainBefore(TJSGCRootList *self, TJSObject in_before_this, TJSObject in_obj)
{
	TJSObject prev;
	
	if (self->fFirst == slim_nil){
		SLIM_ASSERT(in_before_this == slim_nil);
		in_obj->fNext = in_obj; in_obj->fPrev = in_obj;
		self->fFirst = in_obj;
	}else{
		if (in_before_this == self->fFirst)
			self->fFirst = in_obj;
		else if (in_before_this == slim_nil)
			in_before_this = TJSGCRootList_First(self);
		prev = in_before_this->fPrev;
		in_obj->fPrev = prev;
		in_before_this->fPrev = in_obj;
		in_obj->fNext = in_before_this;
		prev->fNext = in_obj;
	}
}

void
JS_ResetEvalCache(TJSClass *self)
{
	jsbFBindContext *bind_context;
	jsbFThread *bind_state;
	jsFGlobalState *gs;
	sii_bool err;

	bind_context = sii_reint_cast(jsbFBindContext *, self->fBindContext);
	bind_state = bind_context->fDefaultState;
	gs = jsFState_GlobalState(bind_state);
	err = jsFGlobalState_ResetEvalCache(gs);
	/* CAUTION: This function is not interested in a result of reseting. */
	SLIM_ASSERT(err || !err);
}
#endif /* end SLIM_CONFIG_LOOM */
