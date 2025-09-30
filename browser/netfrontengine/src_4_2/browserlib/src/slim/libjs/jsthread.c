/*
	jsthread.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* TJSFrame::fInstructionState */
enum {
	JS_INST_STATE_INIT_X = JS_INST_STATE_INIT,
	JS_INST_STATE_BINARYOPERATORDOT1,
	JS_INST_STATE_DOTOPERATOR,
	JS_INST_STATE_TYPEOF,
	JS_INST_STATE_ID,
	JS_INST_STATE_ASSIGN1,
	JS_INST_STATE_ASSIGN2,
	JS_INST_STATE_CALL,
	JS_INST_STATE_COMPOUNDASSIGN_GET,
	JS_INST_STATE_COMPOUNDASSIGN_CONVERT,
	JS_INST_STATE_COMPOUNDASSIGN_PUT,
	JS_INST_STATE_UNARYASSIGN_GET,
	JS_INST_STATE_UNARYASSIGN_CONVERT,
	JS_INST_STATE_UNARYASSIGN_PUT1,
	JS_INST_STATE_UNARYASSIGN_PUT2,
	JS_INST_STATES
};

static void TJSThread_CompletionReg(TJSThread self, iTJSThread *iself, js_ctype in_ctype);
static void TJSThread_CompletionNormal(TJSThread self, iTJSThread *iself, js_ctype in_ctype);
static void TJSThread_Completion(TJSThread self, iTJSThread *iself, js_ctype in_ctype);

/* stack-frame */

#define TJSFrame_Move(dst, src) {slim_memcpy((dst), (src), sizeof(TJSFrame));}

static void
TJSFrame_FinalizeCall(TJSClass *in_class, TJSThread in_thrd, TJSFrame *iself)
{
	iTJSObject *iobj;
	iTJSThread *ithread;
	TJSStringObjectPoolItem *item;

	SLIM_ASSERT(iself->fFCType == JS_F_CONSTRUCT || iself->fFCType == JS_F_CALL);

	if (iself->fFC.uCall.fDeleteProc) {
		SLIM_ASSERT(iself->fCCode != slim_nil);
		(*iself->fFC.uCall.fDeleteProc)(in_thrd, &iself->fFC.uCall.fUserData[0]);
	}

	TJSObject_GCUnlock(in_class, iself->fFObj);
	TJSObject_GCUnlock(in_class, iself->fThis);
	if (iself->fFrameFlag & SLIM_JSFRAME_FLAG_THISISWRAPPER) {
		iobj = TJSObject_Locate(in_class, iself->fThis);
		if (iobj->fClass->fID == SLIM_OBJCLASS_JS_STRING) {
			if ((iobj->fObjectFlag & (SLIM_JSOBJECT_FLAG_REFERED|SLIM_JSOBJECT_FLAG_WRAPPER)) == SLIM_JSOBJECT_FLAG_WRAPPER) {
				SLIM_ASSERT(iobj->fObjectFlag & SLIM_JSOBJECT_FLAG_USEDASTHIS);
				iobj->fObjectFlag &= ~SLIM_JSOBJECT_FLAG_USEDASTHIS;
				ithread = TJSThread_Locate(in_thrd);
				SLIM_ASSERT(TJSValue_IsString(&iobj->fValue));
				item = &ithread->fJSStringObjectPool[JSTHREAD_STRINGPOOL_HASH(TJSValue_JS(&iobj->fValue))];
				item->fJSString = TJSValue_JS(&iobj->fValue);
				item->fJSStringObject = iself->fThis;
				TJSThread_Unlocate(in_thrd);
			}
		}
		TJSObject_Unlocate(in_class, iself->fThis);
	}
	if (iself->fLocal) {
		TJSThread_ObjectPoolSetHash(in_thrd, iself->fLocal, iself->fTJSFunction);
	}

	TJSFunction_Delete(iself->fTJSFunction);
	TJSScope_Delete(iself->fScope);

	TJSRegArray_MakeEmpty(&iself->fReg);
	TJSRegArray_Finalize(&iself->fReg);
}

/* TJSThread */

#define iTJSThread_FCType(iself) ((iself)->fFrame.fFCType)
#define iTJSThread_IsEmpty(iself) (iTJSThread_FCType(iself) == JS_F_EMPTY)
#define iTJSThread_IsEnd(iself) (iTJSThread_FCType(iself) == JS_F_END)
#define iTJSThread_SetCType(iself, ctype) {(iself)->fCType = ctype;}
#define iTJSThread_CType(iself) ((iself)->fCType)
#define iTJSThread_Context(iself) ((iself)->fContext)
#define iTJSThread_CValue(iself) (&(iself)->fCValue)
#define iTJSThread_ProgressLimitTime(iself) ((iself)->fProgressLimitTime)

void
JSThread_Initialize(TJSClass *in_class)
{
	in_class->fThreadFirst = slim_nil;
	in_class->fProgressThread = slim_nil;
}

void
JSThread_Finalize(TJSClass *in_class)
{
}

void
TJSThread_SetCType(TJSThread self, js_ctype in_ctype)
{
	iTJSThread_SetCType(TJSThread_Locate(self), in_ctype);
	TJSThread_Unlocate(self);
}

/*
	If in_v is an object, increments its lockgc counter and set itself. 
	Otherwise, set itself. 
*/

static void
iTJSThread_SetCValue(iTJSThread *iself, TJSValue *in_v)
{
	iTJSObject *iobj;

	if (TJSValue_IsObj(in_v)) {
		TJSObject_GCLock(iself->fClass, TJSValue_Obj(in_v));
		iobj = TJSObject_Locate(iself->fClass, TJSValue_Obj(in_v));
		iobj->fObjectFlag &= ~SLIM_JSOBJECT_FLAG_WRAPPER;
		TJSObject_Unlocate(iself->fClass, TJSValue_Obj(in_v));
	}

	iself->fCValue = *in_v;
}

void
TJSThread_CValue(TJSThread self, TJSValue *out_v)
{
	*out_v = TJSThread_Locate(self)->fCValue;
	TJSThread_Unlocate(self);
}

void
TJSThread_DeleteCValue(TJSThread self)
{
	TJSValue *vp;
	iTJSThread *iself;

	iself = TJSThread_Locate(self);
	vp = &iself->fCValue;
	if (TJSValue_IsObj(vp))
		TJSObject_GCUnlock(iself->fClass, TJSValue_Obj(vp));
	TJSValue_Delete(vp);
	TJSValue_SetUndefined(vp);
	TJSThread_Unlocate(self);
}

static void
TJSThread_SetFCType(TJSThread self, slim_int in_s)
{
	SLIM_ASSERT(self != slim_nil);
	TJSThread_Locate(self)->fFrame.fFCType = in_s;
	TJSThread_Unlocate(self);
}

void
TJSThread_SetCallType(TJSThread self, slim_int in_calltype)
{
	SLIM_ASSERT(self != slim_nil);
	TJSThread_Locate(self)->fCallType = in_calltype;
	TJSThread_Unlocate(self);
}

void
TJSThread_SetFrameUserData(TJSThread self, slim_int in_i, slim_opaque in_data)
{
	iTJSThread *iself;

	SLIM_ASSERT(in_i >=0 && in_i < JS_FRAME_USERDATA_NUM);
	iself = TJSThread_Locate(self);
	SLIM_ASSERT(iself->fFrame.fFCType == JS_F_CALL || iself->fFrame.fFCType == JS_F_CONSTRUCT);
	iself->fFrame.fFC.uCall.fUserData[in_i] = in_data;
	TJSThread_Unlocate(self);
}

slim_opaque
TJSThread_FrameUserData(TJSThread self, slim_int in_i)
{
	iTJSThread *iself;
	slim_opaque data;

	SLIM_ASSERT(in_i >=0 && in_i < JS_FRAME_USERDATA_NUM);
	iself = TJSThread_Locate(self);
	SLIM_ASSERT(iself->fFrame.fFCType == JS_F_CALL || iself->fFrame.fFCType == JS_F_CONSTRUCT);
	data = iself->fFrame.fFC.uCall.fUserData[in_i];
	TJSThread_Unlocate(self);
	return data;
}

void
TJSThread_SetFrameUserDataDeleteProc(TJSThread self, jsframe_userdata_delete_proc in_delete_proc)
{
	iTJSThread *iself;

	iself = TJSThread_Locate(self);
	SLIM_ASSERT(iself->fFrame.fFCType == JS_F_CALL || iself->fFrame.fFCType == JS_F_CONSTRUCT);
	iself->fFrame.fFC.uCall.fDeleteProc = in_delete_proc;
	TJSThread_Unlocate(self);
}

jsframe_userdata_delete_proc
TJSThread_FrameUserDataDeleteProc(TJSThread self)
{
	iTJSThread *iself;
	jsframe_userdata_delete_proc delete_proc;

	iself = TJSThread_Locate(self);
	SLIM_ASSERT(iself->fFrame.fFCType == JS_F_CALL || iself->fFrame.fFCType == JS_F_CONSTRUCT);
	delete_proc = iself->fFrame.fFC.uCall.fDeleteProc;
	TJSThread_Unlocate(self);
	return delete_proc;
}

void
TJSThread_FrameSetDebugData(TJSThread self, slim_opaque in_ddata)
{
	TJSThread_Locate(self)->fFrame.fDebugData = in_ddata;
	TJSThread_Unlocate(self);
}

void
TJSThread_SetUserData(TJSThread self, slim_opaque in_opaque)
{
	TJSThread_Locate(self)->fUserData = in_opaque;
	TJSThread_Unlocate(self);
}

static slim_bool
iTJSThread_IsProgress(iTJSThread *iself)
{
	slim_int state;
	state = iTJSThread_FCType(iself);
	return (state != JS_F_EMPTY && state != JS_F_END);
}

slim_bool
TJSThread_IsProgress(TJSThread self)
{
	slim_bool b;
	b = iTJSThread_IsProgress(TJSThread_Locate(self));
	TJSThread_Unlocate(self);
	return b;
}

slim_int
TJSThread_ProgressLimitTime(TJSThread self)
{
	slim_int limit_time;
	limit_time = iTJSThread_ProgressLimitTime(TJSThread_Locate(self));
	TJSThread_Unlocate(self);
	return limit_time;
}
#ifdef SLIM_CONFIG_DEBUG
static slim_bool
iTJSThread_CheckError(iTJSThread *iself)
{
	slim_int ctype;
	ctype = iTJSThread_CType(iself);
	SLIM_ASSERT(ctype == JS_C_NORMAL || ctype == JS_C_THROW ||
		(ctype >= JS_C_USERERROR && ctype <= JS_C_MEMORYERROR) ||
		(ctype == JS_C_RETURN && iTJSThread_FCType(iself) == JS_F_EMPTY));
	return ctype >= JS_C_USERERROR && ctype <= JS_C_MEMORYERROR;
}
#else
#define iTJSThread_CheckError(iself) (iTJSThread_CType(iself) >= JS_C_USERERROR && iTJSThread_CType(iself) <= JS_C_MEMORYERROR)
#endif

slim_bool
TJSThread_CheckError(TJSThread self)
{
	slim_bool b;
	iTJSThread *iself;
	iself = TJSThread_Locate(self);
	b = iTJSThread_CheckError(iself);
	TJSThread_Unlocate(self);
	return b;
}

#define iTJSThread_CheckMemoryError(iself) (iTJSThread_CType(iself) == JS_C_MEMORYERROR)

void
TJSThread_SetMemoryError(TJSThread self)
{
	iTJSThread *iself;

	JSDebug_NotifyError(TJSThread_JSClass(self));
	iself = TJSThread_Locate(self);
	iself->fThreadFlag |= JSTHREAD_FLAG_MEMORYERROR;
	iTJSThread_SetCType(iself, JS_C_MEMORYERROR);
	TJSThread_Unlocate(self);

#ifdef SLIM_CONFIG_JS_DEBUG
	iself = TJSThread_Lock(self);
	if (iTJSThread_IsProgress(iself))
		JSDebug_ThreadDumpCurrentSource(self, iself);
	TJSThread_Unlock(self);
#endif
}

void
TJSThread_SetUserErrorObject(TJSThread self, TJSObject in_err_obj)
{
	TJSValue v;
	iTJSThread *iself;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	SLIM_ASSERT(in_err_obj != js_obj_nil);

	JSDebug_NotifyError(classe);
	TJSValue_SetObj(&v, classe, in_err_obj);
	iself = TJSThread_Locate(self);
	SLIM_ASSERT(!iTJSThread_CheckError(iself));
	if (!iTJSThread_CheckError(iself)) {
		iself->fThreadFlag |= JSTHREAD_FLAG_USERERROR;
		iTJSThread_SetCType(iself, JS_C_USERERROR);
		iTJSThread_SetCValue(iself, &v);
	}
	TJSThread_Unlocate(self);

#ifdef SLIM_CONFIG_JS_DEBUG
	iself = TJSThread_Lock(self);
	if (iTJSThread_IsProgress(iself))
		JSDebug_ThreadDumpCurrentSource(self, iself);
	TJSThread_Unlock(self);
#endif
}

void
TJSThread_SetNativeError(TJSThread self, slim_int in_err_type)
{
	TJSObject obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

#ifdef SLIM_CONFIG_JS_DEBUG
{
	slim_int type;
	switch(in_err_type) {
	case JS_ERR_EVALERROR: type = SLIM_JSERRMES_EVALERROR; break;
	case JS_ERR_RANGEERROR: type = SLIM_JSERRMES_RANGEERROR; break;
	case JS_ERR_REFERENCEERROR: type = SLIM_JSERRMES_REFERENCEERROR; break;
	case JS_ERR_SYNTAXERROR: type = SLIM_JSERRMES_SYNTAXERROR; break;
	case JS_ERR_TYPEERROR: type = SLIM_JSERRMES_TYPEERROR; break;
	case JS_ERR_URIERROR: type = SLIM_JSERRMES_URIERROR; break;
	default: type = SLIM_JSERRMES_ERROR; break;
	}
	JSDebug_NotifyErrorMessage_NoMessage(self, type);
}
#endif

	obj = JSErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK, in_err_type);
	if (obj) {
		TJSThread_SetUserErrorObject(self, obj);
		TJSObject_GCUnlock(classe, obj);
	}
}

static void
TJSThread_SetInternalError(TJSThread self, slim_int in_err_type, slim_char *in_format,
						   slim_opaque in_arg)
{
	TJSObject obj;
	TJSString js;
	slim_int l;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	obj = JSErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK, in_err_type);
	if (obj) {
		l = js_util_format(slim_nil, 0, in_format, in_arg);
		js = JSString_NewSS(slim_nil, l);
		if (js) {
			l = js_util_format(TJSString_Lock(js), l + 1, in_format, in_arg);
			SLIM_ASSERT(l > 0);
			TJSString_SetLengthX(js, l);	/* adjust length to actural bytes */
			TJSString_Unlock(js);
			TJSValue_SetJS(&v, js);
			TJSObject_PutSS(self, obj, SLIM_TKNAM_JSTOKEN_message, SLIM_TKLEN_JSTOKEN_message,
				&v, JS_A_DONTDELETE);
			TJSString_Delete(js);
		}
		TJSThread_SetUserErrorObject(self, obj);
		TJSObject_GCUnlock(classe, obj);
	}
}

void
TJSThread_SetSyntaxError_Info(TJSThread self, TJSSyntaxErrorInfo *in_info)
{
	TJSObject obj;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	obj = JSErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK, JS_ERR_SYNTAXERROR);
	if (obj) {
		TJSValue_SetJS(&v, in_info->fMessage);
		TJSObject_PutSS(self, obj, SLIM_TKNAM_JSTOKEN_message, SLIM_TKLEN_JSTOKEN_message, &v, JS_A_DONTDELETE);
		TJSValue_SetInt(&v, in_info->fLineNumber);
		TJSObject_PutSS(self, obj, SLIM_T("lineNumber"), 10, &v, JS_A_DONTDELETE);
		TJSThread_SetUserErrorObject(self, obj);
		TJSObject_GCUnlock(classe, obj);
	}
}

void
TJSThread_SetSyntaxError_InvalidAssign(TJSThread self)
{
	TJSSyntaxErrorInfo info;
	slim_int current_line;

	current_line = TJSThread_CurrentLine(self);
	JSDebug_NotifyErrorMessage_InvalidAssign(TJSThread_JSClass(self), current_line);

	info.fMessage = JSString_NewCS(SLIM_T("Assignment operator appears at an invalid position."));
	info.fLineNumber = TJSThread_CurrentLine(self);
	if (info.fMessage) {
		TJSThread_SetSyntaxError_Info(self, &info);
		TJSString_Delete(info.fMessage);
	} else {
		TJSThread_SetMemoryError(self);
	}
}

void
TJSThread_SetTypeError_Function(TJSThread self, TFixedString in_id, TJSValue *in_value)
{
	if (in_id) {
		TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%F is not a function."),
			(slim_opaque)in_id);
	} else {
		TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%s is not a function."),
			(slim_opaque)TJSValue_TypeCSLength(in_value, slim_nil));
	}
	JSDebug_NotifyErrorMessage_NotFunction(self, in_id, in_value);
}

void
TJSThread_SetTypeError_Constructor(TJSThread self, TFixedString in_id, TJSValue *in_value)
{
	if (in_id) {
		TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%F is not a constructor."),
			(slim_opaque)in_id);
	} else {
		TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%s is not a constructor."),
			(slim_opaque)TJSValue_TypeCSLength(in_value, slim_nil));
	}
	JSDebug_NotifyErrorMessage_NotConstructor(self, in_id, in_value);
}

void
TJSThread_SetTypeError_ToObject(TJSThread self, TJSValue *in_value)
{
	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%s cannot be converted to an object."),
		(slim_opaque)TJSValue_TypeCSLength(in_value, slim_nil));
	JSDebug_NotifyErrorMessage_FailToObject(self, in_value);
}

void
TJSThread_SetTypeError_NullDot(TJSThread self, TJSValue *in_vp1, TJSValue *in_vp2)
{
	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%s has no properties."),
		(slim_opaque)TJSValue_TypeCSLength(in_vp1, slim_nil));
	JSDebug_NotifyErrorMessage_NullAccess(self, in_vp1, in_vp2);
}

void
TJSThread_SetTypeError_In(TJSThread self)
{
	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR,
		SLIM_T("Right operand of the 'in' operator is not an object."), slim_nil);
	JSDebug_NotifyErrorMessage_InNotObject(self);
}

void
TJSThread_SetTypeError_Instanceof(TJSThread self)
{
	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR,
		SLIM_T("Right operand of the 'instanceof' operator is not a function."), slim_nil);
	JSDebug_NotifyErrorMessage_InstanceofNotFunction(self);
}

void
TJSThread_SetTypeError_NonGenericMethod(TJSThread self, TJSObject in_obj)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("%s is used with an inappropriate method."),
		(slim_opaque)TJSObject_InvokeNameProc(classe, in_obj));
	JSDebug_NotifyErrorMessage_NotGenericMethod(self, in_obj);
}

void
TJSThread_SetTypeError_PropertyIsNotObject(TJSThread self, slim_char *in_prop)
{
	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR, SLIM_T("Right operand %s of the 'instanceof' operator is not an object."),
		(slim_opaque)in_prop);
	JSDebug_NotifyErrorMessage_NoMessage(self, SLIM_JSERRMES_TYPEERROR);
}

void
TJSThread_SetTypeError_Apply(TJSThread self)
{
	TJSThread_SetInternalError(self, JS_ERR_TYPEERROR,
		SLIM_T("Second argument of 'apply' is not an Array object."), slim_nil);
	JSDebug_NotifyErrorMessage_NoMessage(self, SLIM_JSERRMES_TYPEERROR);
}

void
TJSThread_SetRangeError_Length(TJSThread self)
{
	TJSThread_SetInternalError(self, JS_ERR_RANGEERROR,
		SLIM_T("Array length is invalid."), slim_nil);
	JSDebug_NotifyErrorMessage_OverArrayLength(self);
}

void
TJSThread_SetRangeError_Precision(TJSThread self, slim_int in_p)
{
	TJSThread_SetInternalError(self, JS_ERR_RANGEERROR,
		SLIM_T("Argument %d is out of range."), (slim_opaque)in_p);
	JSDebug_NotifyErrorMessage_NoMessage(self, SLIM_JSERRMES_RANGEERROR);
}

void
TJSThread_SetRangeError_Radix(TJSThread self, slim_int in_r)
{
	TJSThread_SetInternalError(self, JS_ERR_RANGEERROR,
		SLIM_T("Argument %d is out of range."), (slim_opaque)in_r);
	JSDebug_NotifyErrorMessage_NoMessage(self, SLIM_JSERRMES_RANGEERROR);
}

void
TJSThread_SetReferenceError_Notdefined(TJSThread self, TFixedString in_id)
{
	TJSThread_SetInternalError(self, JS_ERR_REFERENCEERROR,
		SLIM_T("%F is not defined."), (slim_opaque)in_id);
	JSDebug_NotifyErrorMessage_VariableNotDefined(self, in_id);
}

void
TJSThread_SetURIError_InvalidURI(TJSThread self)
{
	TJSThread_SetInternalError(self, JS_ERR_URIERROR,
		SLIM_T("URI string is invalid."), slim_nil);
	JSDebug_NotifyErrorMessage_NoMessage(self, SLIM_JSERRMES_URIERROR);
}

void
TJSThread_BeginVisitCode(TJSThread self)
{
	iTJSThread *iself;

	iself = TJSThread_Locate(self);

	iself->fCurrentThreadBuffer.fFObj = iself->fFrame.fFObj;
	if (iself->fFrame.fFObj) {
		SLIM_ASSERT((iself->fFrame.fTJSFunction && !iself->fFrame.fCCode) ||
			(!iself->fFrame.fTJSFunction && iself->fFrame.fCCode));

		/* tjsfunction */
		if (iself->fFrame.fTJSFunction) {
			TJSFunction_BeginVisit(iself->fFrame.fTJSFunction, iself->fFrame.fPC, &iself->fCurrentThreadBuffer.fCodeVisit);
		}
	}

	TJSThread_Unlocate(self);
}

void
TJSThread_EndVisitCode(TJSThread self)
{
	iTJSThread *iself;

	iself = TJSThread_Locate(self);

	SLIM_ASSERT(iself->fCurrentThreadBuffer.fFObj == iself->fFrame.fFObj);
	iself->fCurrentThreadBuffer.fFObj = js_obj_nil;

	if (iself->fFrame.fFObj) {
		SLIM_ASSERT((iself->fFrame.fTJSFunction && !iself->fFrame.fCCode) ||
			(!iself->fFrame.fTJSFunction && iself->fFrame.fCCode));

		if (iself->fFrame.fTJSFunction) {
			TJSFunction_EndVisit(iself->fFrame.fTJSFunction, &iself->fCurrentThreadBuffer.fCodeVisit);
		}
	}
	TJSThread_Unlocate(self);
}

static void
TJSThread_SetNext(TJSClass *in_class, TJSThread self, TJSThread in_next)
{
	if (self) {
		TJSThread_Locate(self)->fNext = in_next;
		TJSThread_Unlocate(self);
	} else {
		in_class->fThreadFirst = in_next;
	}
}

TJSThread
TJSThread_Next(TJSClass *in_class, TJSThread self)
{
	TJSThread next;

	SLIM_ASSERT(self != slim_nil);
	next = TJSThread_Locate(self)->fNext;
	TJSThread_Unlocate(self);
	return next;
}

TJSRegArray *
TJSThread_LockReg(TJSThread self)
{
	return &TJSThread_Lock(self)->fFrame.fReg;
}

TJSFrame *
TJSThread_LockFrame(TJSThread self)
{
	return &TJSThread_Lock(self)->fFrame;
}

TJSFrameArray *
TJSThread_LockStack(TJSThread self)
{
	return &TJSThread_Lock(self)->fStack;
}

static void
TJSThread_RemoveList(TJSClass *in_class, TJSThread self)
{
	TJSThread prev, top;

	prev = slim_nil;
	top = TJSThread_First(in_class);
	while(top != self && top != slim_nil) {
		prev = top;
		top = TJSThread_Next(in_class, top);
	}
	SLIM_ASSERT(top != slim_nil);
	TJSThread_SetNext(in_class, prev, TJSThread_Next(in_class, self));
}

static slim_int
TJSThread_CheckCount(TJSThread self, iTJSThread *iself)
{
	iself->fThreadFlag &= ~JSTHREAD_FLAG_CHECKCOUNT;
	if (iself->fFrame.fCount > JS_LOOP_COUNT) {
		SLIM_JS_DP(iself->fClass, ("loop count = %d", iself->fFrame.fCount));
		iself->fFrame.fCount = 0;
		TJSThread_SetFatalError(self);
		return SLIM_E_NOMEM; /* Ugh!: */
	}
	return SLIM_E_OK;
}

void
TJSThread_RequestGetter(TJSThread self, TJSObject in_this, TJSObject in_getter)
{
	iTJSThread *iself;
	TJSClass *classe;
	iself = TJSThread_Locate(self);
	classe = iself->fClass;
	SLIM_ASSERT(!iTJSThread_CheckBreakProgress(iself));
	iself->fThreadFlag |= JSTHREAD_FLAG_REQUESTGETTER;
	iself->fInternalParameter.uRequestGetter.fThis = in_this;
	TJSObject_GCLock(classe, in_this);
	iself->fInternalParameter.uRequestGetter.fGetter = in_getter;
	TJSObject_GCLock(classe, in_getter);
	TJSThread_Unlocate(self);
}

static void
TJSThread_InvokeGetter(TJSThread self, iTJSThread *iself)
{
	TJSObject this_object, getter_object;
	TJSRegArray *reg = &iself->fFrame.fReg;
	TJSClass *classe = iself->fClass;

	/* call this.getter() */
	this_object = iself->fInternalParameter.uRequestGetter.fThis;
	getter_object = iself->fInternalParameter.uRequestGetter.fGetter;

	reg->fArgc = 0; /* no argument */
	reg->fRet = -1;
	reg->fRefSize = 1;
	iself->fFrame.fFrameFlag |= SLIM_JSFRAME_FLAG_REQUESTINTERNALRETURN;
	TJSThread_EndVisitCode(self);
	TJSFunctionObject_InvokeCall(self, this_object, getter_object, reg);
	TJSThread_BeginVisitCode(self);
	TJSObject_GCUnlock(classe, this_object);
	TJSObject_GCUnlock(classe, getter_object);
	iself->fThreadFlag &= ~JSTHREAD_FLAG_REQUESTGETTER;
}

void
TJSThread_RequestSetter(TJSThread self, TJSObject in_this, TJSObject in_setter_object, TJSValue *in_assign_value)
{
	iTJSThread *iself;
	TJSClass *classe;

	SLIM_ASSERT(!TJSValue_IsGetterSetter(in_assign_value));
	iself = TJSThread_Locate(self);
	classe = iself->fClass;
	SLIM_ASSERT(!iTJSThread_CheckBreakProgress(iself));
	iself->fThreadFlag |= JSTHREAD_FLAG_REQUESTSETTER;
	iself->fInternalParameter.uRequestSetter.fThis = in_this;
	TJSObject_GCLock(classe, in_this);
	iself->fInternalParameter.uRequestSetter.fSetter = in_setter_object;
	TJSObject_GCLock(classe, in_setter_object);
	TJSValue_Use(in_assign_value, &iself->fInternalParameter.uRequestSetter.fAssignValue);
	if (TJSValue_IsObj(in_assign_value))
		TJSObject_GCLock(classe, TJSValue_Obj(in_assign_value));
	TJSThread_Unlocate(self);
}

static void
TJSThread_InvokeSetter(TJSThread self, iTJSThread *iself)
{
	TJSObject this_object, setter_object;
	TJSRegArray *reg = &iself->fFrame.fReg;
	TJSValue *assign_value, value;
	TJSClass *classe = iself->fClass;
	slim_bool ok;

	/* call this.setter(assign_value) */
	this_object = iself->fInternalParameter.uRequestSetter.fThis;
	setter_object = iself->fInternalParameter.uRequestSetter.fSetter;
	assign_value = &iself->fInternalParameter.uRequestSetter.fAssignValue;
	TJSValue_Use(assign_value, &value);
	ok = TJSRegArray_Append(&iself->fFrame.fReg, &value) >= 0;
	if (!ok) {
		TJSValue_Delete(&value);
		TJSThread_SetMemoryError(self);
		goto exit;
	}
	reg->fArgc = 1; /* one argument */
	reg->fRet = -1;
	reg->fRefSize = 1;
	iself->fFrame.fFrameFlag |= SLIM_JSFRAME_FLAG_REQUESTINTERNALRETURN;
	TJSThread_EndVisitCode(self);
	TJSFunctionObject_InvokeCall(self, this_object, setter_object, reg);
	TJSThread_BeginVisitCode(self);
exit:
	TJSObject_GCUnlock(classe, this_object);
	TJSObject_GCUnlock(classe, setter_object);
	if (TJSValue_IsObj(assign_value)) {
		TJSObject_GCUnlock(classe, TJSValue_Obj(assign_value));
	}
	TJSValue_Delete(assign_value);
	iself->fThreadFlag &= ~JSTHREAD_FLAG_REQUESTSETTER;
}

static void
TJSThread_MoveInternalReturnValue(TJSThread self, iTJSThread *iself, TJSValue *out_value)
{
	SLIM_ASSERT(iself->fThreadFlag & JSTHREAD_FLAG_INTERNALRETURN);

	TJSValue_Move(out_value, &iself->fInternalParameter.uReturn.fReturnValue);
	if (TJSValue_IsObj(out_value)) {
		TJSObject_GCUnlock(TJSValue_ObjClass(out_value), TJSValue_Obj(out_value));
	}
	iself->fThreadFlag &= ~JSTHREAD_FLAG_INTERNALRETURN;
}

static void
TJSThread_TidyInternalReturnValue(TJSThread self, iTJSThread *iself)
{
	TJSValue *value;

	SLIM_ASSERT(iself->fThreadFlag & JSTHREAD_FLAG_INTERNALRETURN);

	value = &iself->fInternalParameter.uReturn.fReturnValue;
	if (TJSValue_IsObj(value)) {
		TJSObject_GCUnlock(TJSValue_ObjClass(value), TJSValue_Obj(value));
	}
	TJSValue_Delete(value);
	iself->fThreadFlag &= ~JSTHREAD_FLAG_INTERNALRETURN;
}

static void
TJSThread_TidyInternalParameter(TJSThread self)
{
	iTJSThread *iself;
	TJSClass *classe;
	TJSValue *value;

	iself = TJSThread_Lock(self);
	classe = iself->fClass;
	if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER) {
		TJSObject_GCUnlock(classe, iself->fInternalParameter.uRequestGetter.fThis);
		TJSObject_GCUnlock(classe, iself->fInternalParameter.uRequestGetter.fGetter);
		iself->fThreadFlag &= ~JSTHREAD_FLAG_REQUESTGETTER;
	}
	if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTSETTER) {
		TJSObject_GCUnlock(classe, iself->fInternalParameter.uRequestSetter.fThis);
		TJSObject_GCUnlock(classe, iself->fInternalParameter.uRequestSetter.fSetter);
		value = &iself->fInternalParameter.uRequestSetter.fAssignValue;
		if (TJSValue_IsObj(value)) {
			TJSObject_GCUnlock(classe, TJSValue_Obj(value));
		}
		TJSValue_Delete(value);
		iself->fThreadFlag &= ~JSTHREAD_FLAG_REQUESTSETTER;
	}
	if (iself->fThreadFlag & JSTHREAD_FLAG_INTERNALRETURN) {
		TJSThread_TidyInternalReturnValue(self, iself);
	}
	TJSThread_Unlock(self);
}

TJSThread
JSThread_New(TJSContext in_cnt)
{
	TJSThread self;
	iTJSThread *iself;
	TJSFrameArray stack;
	TJSClass *classe;
	slim_bool b;
	slim_int i;

	SLIM_ASSERT(in_cnt != slim_nil);

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
	b = TJSFrameArray_Initialize(&stack);
	SLIM_FROM_POP();
	if (!b)
		return slim_nil;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);

/*#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_JSENGINE);
#endif*/ /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
	self = (TJSThread)slim_handle_alloc(sizeof(iTJSThread));
/*#ifdef SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES
	slim_consumption_memory_type(SLIM_CONSUMPTION_MEMORY_TYPE_UNDEFINED);
#endif*/ /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */

	SLIM_FROM_POP();
	if (!self) {
		TJSFrameArray_Finalize(&stack);
		return slim_nil;
	}

	classe = TJSContext_JSClass(in_cnt);
	iself = TJSThread_Locate(self);
	iself->fClass = classe;
	iself->fContext = in_cnt;
	iself->fCharSet = TJSContext_CharSet(in_cnt);
	iself->fFrame.fFCType = JS_F_EMPTY;
	iself->fFrame.fFrameFlag = SLIM_FLAG_NONE;
	iself->fFrame.fCount = 0;
	iself->fFrame.fFObj = slim_nil;
	iself->fFrame.fContextObject = slim_nil;
	TJSFrameArray_Move(&iself->fStack, &stack);
	iself->fCallType = -1;
	iself->fCType = JS_C_NORMAL;
	TJSValue_SetUndefined(&iself->fCValue);
	iself->fThreadFlag = SLIM_FLAG_NONE;
	iself->fUserData = slim_nil;
	iself->fPooledObjects = 0;
	for (i = 0; i < JSTHREAD_STRINGPOOL_MAX; i++) {
		iself->fJSStringObjectPool[i].fJSString = slim_nil;
		iself->fJSStringObjectPool[i].fJSStringObject = slim_nil;
#ifdef SLIM_CONFIG_JS_DEBUG
		iself->fJSStringObjectPool[i].fDebugCount = 0;
#endif
	}
	iself->fExecutionTimeout = classe->fExecutionTimeout;
	if (iself->fExecutionTimeout < 0 || (classe->fPostTimeoutDialogProc == slim_nil)) {
		iself->fThreadFlag |= (JSTHREAD_FLAG_IGNORE_TIMEOUT|JSTHREAD_FLAG_ENABLE_LOOPCOUNT);
	}
	iself->fElapsedTime = 0;
#ifdef SLIM_CONFIG_JS_DEBUG
	iself->fBreakStackDepth = SLIM_INT_MIN;
	if (classe->fThreadUsage)
		iself->fUsage = classe->fThreadUsage;
	else
		iself->fUsage = SLIM_T("Script");
#endif
	TJSThread_Unlocate(self);
#ifdef SLIM_CONFIG_JS_DEBUG
	{
		slim_int tick = slimGetTickCount();
		iself = TJSThread_Locate(self);
		iself->fStartTickCount = tick;
		TJSThread_Unlocate(self);
		SLIM_JS_DP(classe, ("jsthread new %x: %8d", self, tick));
	}
#endif
	TJSThread_SetNext(classe, self, TJSThread_First(classe));
	classe->fThreadFirst = self;
	return self;
}

TJSThread
JSThread_NewSS(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line,
				slim_int in_codetype, slim_int in_func_flag, TJSScope in_scope)
{
	TJSThread self;
	TJSObject fobj, context_object;
	TJSClass *classe;
	TJSObject thisobj;
	TJSScope scope;

	classe = TJSContext_JSClass(in_cnt);

	self = JSThread_New(in_cnt);
	if (!self)
		return slim_nil;
	context_object = TJSContext_ContextObject(in_cnt);
	if (in_func_flag & JS_FUNCTION_FLAG_BINARY) {
		fobj = JSFunctionObject_NewBin(self, context_object, JS_OBJ_GCLOCK, in_scope, in_s, in_len, in_codetype, in_func_flag);
	} else {
		fobj = JSFunctionObject_NewSS(self, context_object, JS_OBJ_GCLOCK, in_scope, slim_nil, 0, in_s, in_len, in_line, in_codetype, in_func_flag);
	}
	if (!fobj)
		goto memory_error1;
	if (!TJSThread_Begin(self))
		goto memory_error2;
	scope = TJSFunctionObject_Scope(classe, fobj);
	thisobj = TJSScope_Head(scope);
	SLIM_ASSERT(SLIM_IF_THEN((in_codetype == JS_CODETYPE_GLOBAL), (thisobj == TJSContext_GObj(in_cnt))));
	if (!TJSThread_InvokeCall(self, thisobj, fobj)) {
		TJSThread_End(self);
		goto memory_error2;
	}
	TJSObject_GCUnlock(classe, fobj);
	return self;

 memory_error2:
	TJSObject_GCUnlock(classe, fobj);
 memory_error1:
	TJSThread_ThrowError(self);
	TJSThread_Delete(self);
	return slim_nil;
}

static void
TJSThread_Remove(TJSClass *in_classe, TJSThread self)
{
	iTJSThread *iself;

	SLIM_ASSERT(TJSThread_IsEmpty(self));
	TJSThread_RemoveList(in_classe, self);
	iself = TJSThread_Locate(self);
	TJSFrameArray_Finalize(&iself->fStack);
	TJSThread_Unlocate(self);
	slim_handle_free((slim_handle)self);
}

/*
	make empty call-stack. 
 */

static void
TJSThread_TidyCallStack(TJSThread self)
{
	slim_int state;

	SLIM_ASSERT(self);

	for (;;) {
		state = TJSThread_FCType(self);
		if (state == JS_F_EMPTY) {
			return;
		} else if (state == JS_F_END) {
			return;
		}
		TJSThread_BeginVisitCode(self);
		TJSThread_CompletionReg(self, TJSThread_Lock(self), JS_C_MAKEEMPTY);
		TJSThread_Unlock(self);
		TJSThread_EndVisitCode(self);
	}
}

void
TJSThread_Delete(TJSThread self)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	/* remove JSTimeoutDialog command */
	if (classe->fZapTimeoutRelatedCommandsProc) {
		(*classe->fZapTimeoutRelatedCommandsProc)((slim_opaque)self);
	}

#ifdef SLIM_CONFIG_JS_DEBUG
	{
		iTJSThread *iself;
		slim_int tick, i;
		tick = slimGetTickCount();
		iself = TJSThread_Lock(self);
		SLIM_JS_DP(classe, ("jsthread del %x: %8d %8d/%8d", self, tick, iself->fElapsedTime, tick - iself->fStartTickCount));
		SLIM_JS_DPW(classe, ("string hash distribute: "));
		for (i = 0; i < JSTHREAD_STRINGPOOL_MAX; i++) {
			SLIM_JS_DPW(classe, ("%d ", iself->fJSStringObjectPool[i].fDebugCount));
		}
		SLIM_JS_DP(classe, (""));
		TJSThread_Unlock(self);
	}
#endif

	if (classe->fProgressThread == self)
		classe->fProgressThread = TJSThread_Next(classe, self);
	if (TJSThread_IsEnd(self) || TJSThread_IsProgress(self)) {
		TJSThread_End(self);
	}
	SLIM_ASSERT(TJSThread_IsEmpty(self));
	TJSThread_TidyCallStack(self);
	TJSThread_TidyInternalParameter(self);
	TJSThread_DeleteCValue(self);
	TJSThread_ObjectPoolMakeEmpty(self);
	TJSThread_Remove(classe, self);
}

void
TJSThread_ObjectPoolSetHash(TJSThread self, TJSObject in_obj, TJSFunction in_function)
{
	iTJSThread *iself;
	TJSClass *classe;
	iTJSObject *iobj;

	iself = TJSThread_Locate(self);
	classe = iself->fClass;
	if (iself->fPooledObjects < JSTHREAD_OBJECTPOOL_MAX) {
		iobj = TJSObject_Locate(classe, in_obj);
		if (iTJSObject_CheckUseHash(iobj) && (iobj->fGCLockCount == 1)) {
			if ((iobj->fObjectFlag & (SLIM_JSOBJECT_FLAG_TEMPORARY|SLIM_JSOBJECT_FLAG_REFERED)) == SLIM_JSOBJECT_FLAG_TEMPORARY) {
				iself->fObjectPool[iself->fPooledObjects++] = in_obj;
				TJSObject_Unlocate(classe, in_obj);
				TJSThread_Unlocate(self);
				return;
			} else {
				TJSFunction_OrFlag(in_function, JS_FUNCTION_FLAG_DONTUSEHASH);
			}
		}
		TJSObject_Unlocate(classe, in_obj);
	}
	TJSObject_GCUnlock(classe, in_obj);
	TJSThread_Unlocate(self);
	return;
}

TJSObject
TJSThread_ObjectPoolGetHash(TJSThread self)
{
	iTJSThread *iself;
	TJSObject obj;

	iself = TJSThread_Locate(self);
	if (iself->fPooledObjects > 0) {
		obj = iself->fObjectPool[--iself->fPooledObjects];
		TJSThread_Unlocate(self);
		return obj;
	}
	TJSThread_Unlocate(self);
	return slim_nil;
}

void
TJSThread_ObjectPoolMakeEmpty(TJSThread self)
{
	iTJSThread *iself;

	iself = TJSThread_Locate(self);
	while(iself->fPooledObjects > 0) {
		TJSObject_GCUnlock(iself->fClass, iself->fObjectPool[--iself->fPooledObjects]);
	}
	TJSThread_Unlocate(self);
}

static TJSObject
TJSThread_SearchBaseObject_V(TJSThread self, TJSScope in_scope, TJSValue_ID *in_code,
							 TJSListVisitN *inout_visit, TJSDirectAccessor *out_accessor)
{
	TJSObject obj;
	TJSScope next;
	slim_bool b;
	TJSDirectAccessor accessor;

	if (in_code->fIDFlag & SLIM_JSCODE_FLAG_LOCALVAR) {
		accessor = TJSScope_Accessor(in_scope);
		if (accessor) {
			obj = TJSScope_Head(in_scope);
			*out_accessor = accessor;
			return obj;
		}
	}
	*out_accessor = slim_nil;
	while(in_scope) {
		TJSScope_HT(in_scope, &obj, &next);
		b = TJSObject_InvokeHasProperty_V(self, obj, in_code->fID, inout_visit);
		if (TJSThread_CheckBreakProgress(self))
			return js_obj_nil;
		if (b)
			return obj;
		in_scope = next;
	}
	return js_obj_nil;
}

static slim_bool
TJSThread_InvokeGetScope_V(TJSThread self, TJSScope in_scope, TJSValue_ID *in_code,
						 TJSValue *out_v, TJSListVisitN *inout_visit)
{
	TJSObject obj;
	TJSScope next;
	slim_bool b;
	TJSDirectAccessor accessor;
	TJSValue *value;

	if (in_code->fIDFlag & SLIM_JSCODE_FLAG_LOCALVAR) {
		accessor = TJSScope_Accessor(in_scope);
		if (accessor) {
			SLIM_ASSERT(TJSBindHash_IndexOfProperty((TJSBindHash)accessor, in_code->fID) == in_code->fLocalIndex);
			value = TJSDirectAccessor_LocateItem(accessor, in_code->fLocalIndex);
			TJSValue_Use(value, out_v);
			TJSDirectAccessor_UnlocateItem(accessor, in_code->fLocalIndex);
			SLIM_ASSERT(!TJSValue_IsGetterSetter(out_v));
			if (!(TJSValue_IsDelayObj(out_v)))
				return slim_true;
		}
	}
	while (in_scope) {
		TJSScope_HT(in_scope, &obj, &next);
		b = TJSObject_InvokeGet_V(self, obj, in_code->fID, JS_OBJECTGET_FLAG_LOOKUPGETTER, out_v, inout_visit);
		if (TJSThread_CheckBreakProgress(self))
			return slim_false;
		if (b) {
			if (TJSValue_IsGetterSetter(out_v)) {
				if (TJSValue_GetterObject(out_v) != slim_nil) {
					TJSThread_RequestGetter(self, obj, TJSValue_GetterObject(out_v));
					return slim_false;
				} else {
					TJSValue_SetUndefined(out_v);
				}
			} else {
				TJSValue_Use(out_v, out_v);
			}
			return slim_true;
		}
		in_scope = next;
	}
	TJSThread_SetReferenceError_Notdefined(self, in_code->fID);
	return slim_false;
}

/*
	GetValue(V)
*/

static slim_bool
TJSThread_InvokeGetValue_V(TJSThread self, TJSObject in_obj, TFixedString in_id, TJSValue *out_v,
						   TJSListVisitN *inout_visit)
{
	if (!in_obj) {
		TJSThread_SetReferenceError_Notdefined(self, in_id);
		return slim_false;
	}
	TJSObject_InvokeGet_V(self, in_obj, in_id, JS_OBJECTGET_FLAG_LOOKUPGETTER, out_v, inout_visit);
	if (TJSThread_CheckBreakProgress(self))
		return slim_false;
	if (TJSValue_IsGetterSetter(out_v)) {
		if (TJSValue_GetterObject(out_v) != slim_nil) {
			TJSThread_RequestGetter(self, in_obj, TJSValue_GetterObject(out_v));
			return slim_false;
		} else {
			TJSValue_SetUndefined(out_v);
		}
	} else {
		TJSValue_Use(out_v, out_v);
	}
	JSDebug_ThreadNotifyObjectGet(self, in_obj, in_id, out_v);
	return slim_true;
}

static slim_bool
TJSThread_InvokeGet(TJSThread self, TJSObject in_obj, TFixedString in_id, TJSValue *out_v)
{
	TJSObject_InvokeGet(self, in_obj, in_id, JS_OBJECTGET_FLAG_LOOKUPGETTER, out_v);
	if (TJSThread_CheckBreakProgress(self)) {
		return slim_false;
	}
	if (TJSValue_IsGetterSetter(out_v)) {
		if (TJSValue_GetterObject(out_v) != slim_nil) {
			TJSThread_RequestGetter(self, in_obj, TJSValue_GetterObject(out_v));
			return slim_false;
		} else {
			TJSValue_SetUndefined(out_v);
		}
	} else {
		TJSValue_Use(out_v, out_v);
	}
	JSDebug_ThreadNotifyObjectGet(self, in_obj, in_id, out_v);
	return slim_true;
}

static slim_bool
TJSThread_InvokePut(TJSThread self, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v)
{
	slim_int err;
	TJSCanPutInfo canput;
	slim_bool ok;

	err = TJSObject_InvokeCanPut(self, in_obj, in_prop, &canput);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP ||
			err == SLIM_E_EXCEPTION || err == SLIM_E_NOMEM);
		return slim_false;
	}
	if (canput.fAttrFlag & JS_A_GETTERSETTER) {
		if (canput.fSetterObject != slim_nil) {
			TJSThread_RequestSetter(self, in_obj, canput.fSetterObject, in_v);
			return slim_false;
		}
	}
	if (canput.fAttrFlag & JS_A_READONLY)
		return slim_true;
	ok = TJSObject_InvokePutX(self, in_obj, in_prop, in_v, canput.fAttrFlag & JS_A_HOST);
	if (TJSThread_CheckBreakProgress(self)) {
		SLIM_ASSERT(!ok);
		return slim_false;
	}
	return ok;
}

slim_bool
TJSThread_ThrowError(TJSThread self)
{
	iTJSThread *iself;

	iself = TJSThread_Lock(self);
	if (iTJSThread_CheckMemoryError(iself)) {
		TJSThread_Unlock(self);
		return slim_false;
	}

	SLIM_ASSERT(iTJSThread_CType(iself) == JS_C_USERERROR);
	SLIM_ASSERT(iself->fThreadFlag & JSTHREAD_FLAG_USERERROR);
	iself->fThreadFlag &= ~JSTHREAD_FLAG_USERERROR;
	iTJSThread_SetCType(iself, JS_C_NORMAL);

	/* An error object must be set. */
	TJSThread_Completion(self, iself, JS_C_THROW);
	TJSThread_Unlock(self);
	return slim_true;
}

slim_bool
TJSThread_Begin(TJSThread self)
{
	iTJSThread *iself;
	TJSRegArray *reg;

	SLIM_ASSERT(TJSThread_IsEmpty(self));
	
	iself = TJSThread_Lock(self);
	iself->fRegContainer = JSRegContainerArray_New();
	if (!iself->fRegContainer) {
		TJSThread_Unlock(self);
		TJSThread_SetMemoryError(self);
		return slim_false;
	}
	reg = &iself->fFrame.fReg;
	if (!TJSRegArray_Initialize(reg, iself->fRegContainer, slim_nil)) {
		TJSRegContainerArray_Delete(iself->fRegContainer);
		TJSThread_Unlock(self);
		TJSThread_SetMemoryError(self);
		return slim_false;
	}

	reg->fArgc = 0;
	reg->fRefSize = 1;
	iself->fFrame.fFObj = js_obj_nil;
	TJSThread_Unlock(self);
	TJSThread_SetFCType(self, JS_F_END);
	TJSThread_SetCType(self, JS_C_NORMAL);
	TJSThread_DeleteCValue(self);
	return slim_true;
}

void
TJSThread_End(TJSThread self)
{
	iTJSThread *iself;

	SLIM_ASSERT(TJSThread_CheckMemoryError(self) || TJSThread_IsEnd(self) ||
		TJSThread_IsProgress(self));
	TJSThread_TidyCallStack(self);
	iself = TJSThread_Locate(self);
	TJSRegArray_MakeEmpty(&iself->fFrame.fReg);
	TJSRegArray_Finalize(&iself->fFrame.fReg);
	TJSRegContainerArray_Delete(iself->fRegContainer);
	iself->fFrame.fFCType = JS_F_EMPTY;
	TJSThread_Unlocate(self);
}

slim_bool
TJSThread_InvokeCall(TJSThread self, TJSObject in_this, TJSObject in_function)
{
	iTJSThread *iself;

	SLIM_ASSERT(TJSThread_IsEnd(self));

	iself = TJSThread_Lock(self);
	if (!TJSFunctionObject_InvokeCall(self, in_this, in_function, &iself->fFrame.fReg)) {
		TJSThread_Unlock(self);
		TJSThread_ThrowError(self);
		return slim_false;
	}
	TJSThread_Unlock(self);
	return slim_true;
}

static slim_int
iTJSThread_JmpLabel(iTJSThread *iself, TJSAddr in_label)
{
	slim_int addr;
	addr = (slim_int)in_label;
	if (addr != -1) {
		if (addr <= iself->fFrame.fPC) {
			if ((iself->fThreadFlag & JSTHREAD_FLAG_ENABLE_LOOPCOUNT) && (++iself->fFrame.fCount > JS_LOOP_COUNT)) {
				iself->fThreadFlag |= JSTHREAD_FLAG_CHECKCOUNT;
			}
		}
		iself->fFrame.fPC = addr;
		iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
	}
	return addr;
}

static void
TJSThread_BranchJmp(TJSThread self, iTJSThread *iself, TJSAddr in_label, slim_int in_depth)
{
	iself->fCTarget = in_label;
	iself->fCDepth = in_depth;
	TJSValue_SetUndefined(&iself->fCValue);
	if (iself->fCDepth <= 0) {
		SLIM_ASSERT(iself->fCDepth == 0);
		iTJSThread_JmpLabel(iself, iself->fCTarget);
		iTJSThread_SetCType(iself, JS_C_NORMAL);
		return;
	}
	TJSThread_Completion(self, iself, JS_C_BREAK);
}

static void
TJSThread_BranchFunction(TJSThread self, iTJSThread *iself, TJSFunction in_function, TJSObject in_context_object)
{
	TFixedString name;
	TJSObject obj, funcobj;
	TJSScope scope;
	TJSValue v;

	SLIM_UNINITIALIZE(obj = js_obj_nil);

	name = TJSFunction_FuncName(in_function);
	if (name != slim_nil) {
		obj = JSObjectObject_New(self, in_context_object, JS_OBJ_GCLOCK);
		if (!obj)
			goto memory_error1;
		scope = JSScope_New(obj, iself->fFrame.fScope);
		if (!scope) {
			TJSThread_SetMemoryError(self);
			goto memory_error2;
		}
		funcobj = JSFunctionObject_New(self, in_context_object, JS_OBJ_GCLOCK, in_function, scope);
		TJSScope_Delete(scope);
		if (!funcobj)
			goto memory_error2;
		TJSValue_SetObj(&v, iself->fClass, funcobj);
		if (!TJSObject_Put(self, obj, name, &v, JS_A_DONTDELETE | JS_A_READONLY))
			goto memory_error3;
	} else {
		funcobj = JSFunctionObject_New(self, in_context_object, JS_OBJ_GCLOCK, in_function, iself->fFrame.fScope);
		if (!funcobj)
			goto memory_error1;
	}
	TJSValue_SetObj(&v, iself->fClass, funcobj);
	/* No error check needs */
	TJSRegArray_Put(self, &iself->fFrame.fReg, &v);
memory_error3:
	TJSObject_GCUnlock(iself->fClass, funcobj);
memory_error2:
	if (name != slim_nil)
		TJSObject_GCUnlock(iself->fClass, obj);
memory_error1:;
}

/* Initialize Object literal, Array literal */
/*
	{id1:value1, ...}

	stk[-3...-1] ==> [obj] [id1] [value1]
*/

static slim_bool
TJSThread_BranchDotassign2(TJSThread self, TJSRegArray *in_reg)
{
	TJSValue *vp0, *vp1, *vp2, *top;
	TFixedString id;
	TJSObject obj, getter_object, setter_object;
	slim_bool ok;
	slim_int err;

	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 3);
	if (TJSRegArray_Length(in_reg) < 3) {
		TJSThread_SetFatalError(self);
		return slim_false;
	}
	top = TJSRegArray_LockTop(in_reg);
	vp0 = &top[-3];
	SLIM_ASSERT(TJSValue_IsObj(vp0));
	obj = TJSValue_Obj(vp0);
	vp1 = &top[-2];
	vp2 = &top[-1];

	id = TJSValue_MakeFixedString(vp1);
	if (!id) {
		TJSThread_SetMemoryError(self);
		goto exit;
	}
	if ((TJSValue_IsLID(vp1)) && (vp1->uID.fIDFlag & (SLIM_JSCODE_FLAG_GETTER|SLIM_JSCODE_FLAG_SETTER))) {
		if (vp1->uID.fIDFlag & SLIM_JSCODE_FLAG_GETTER) {
			getter_object = TJSValue_FObj(vp2);
			setter_object = slim_nil;
		} else {
			getter_object = slim_nil;
			setter_object = TJSValue_FObj(vp2);
		}
		SLIM_ASSERT(getter_object != slim_nil || setter_object != slim_nil);
		err = TJSObject_InvokeDefineGetterSetter(self, obj, id, getter_object, setter_object);
		ok = (err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
	} else {
		ok = TJSObject_InvokePut(self, obj, id, vp2);
		if (TJSThread_CheckBreakProgress(self)) {
			ok = slim_false;
		}
	}
	TFixedString_Delete(id);
	if (!ok)
		goto exit;

	TJSValue_Delete(vp1);
	TJSValue_Delete(vp2);
	TJSRegArray_UnlockTop(in_reg);
	TJSRegArray_RemoveLastN(in_reg, 2);
	return slim_true;

exit:
	TJSRegArray_UnlockTop(in_reg);
	return slim_false;
}

/*
header process of for-in statement.

	for(base_obj.id in enum_obj);

	stk[-4...-1] ==> [base_obj] [id] [undefined] [enum_obj]
*/

static void
TJSThread_BranchForin(TJSThread self, iTJSThread *iself)
{
	slim_int len, err;
	TJSCanPutInfo canput;
	TFixedString id;
	TJSObject obj, base;
	TJSValue v;

	len = TJSRegArray_Length(&iself->fFrame.fReg);
	SLIM_ASSERT(len >= 4);

	/* base.id */
	SLIM_VERIFY(TJSRegArray_GetItemRef(&iself->fFrame.fReg, len - 4, &base, &id));
	if (!base) {
		base = TJSContextObject_GlobalObject(iself->fClass, iself->fFrame.fContextObject);
	}
	err = TJSObject_InvokeCanPut(self, base, id, &canput);
	if (err != SLIM_E_OK)
		return;

	/* ToObject(enum_obj) */
	TJSRegArray_GetItemX(&iself->fFrame.fReg, len - 1, &v);
	if (TJSValue_IsNull(&v) || TJSValue_IsUndefined(&v)) {
		obj = slim_nil;
	} else if (TJSValue_IsObj(&v)) {
		obj = TJSValue_Obj(&v);
		err = TJSObject_InvokeFirstEnumObject(self, obj, &obj);
		if (err != SLIM_E_OK)
			return;
	} else {
		obj = JSObject_NewVal(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK, &v);
		if (!obj)
			return;
	}
	TJSValue_Delete(&v);
	TJSRegArray_RemoveLast(&iself->fFrame.fReg);	/* [enum_obj] */

	TJSObject_GCLock(iself->fClass, base);
	TJSRegArray_RemoveLast(&iself->fFrame.fReg);	/* [undefined] */
	TJSRegArray_RemoveLast(&iself->fFrame.fReg);	/* [id] */
	TJSRegArray_TidyLast(&iself->fFrame.fReg);		/* [base_obj] */

	if (TJSFrameArray_Append(&iself->fStack, &iself->fFrame) == -1) {
		TJSThread_SetMemoryError(self);
		if (obj)
			TJSObject_GCUnlock(iself->fClass, obj);
		TJSObject_GCUnlock(iself->fClass, base);
		TFixedString_Delete(id);
	} else {
		iself->fFrame.fFCType = JS_F_FORIN;
		iself->fFrame.fFC.uForin.fEnumObj = obj;
		iself->fFrame.fFC.uForin.fBaseObj = base;
		iself->fFrame.fFC.uForin.fEnumID = id;
		iself->fFrame.fFC.uForin.fEnumCookie.fCurrentObj = obj;
		iself->fFrame.fFC.uForin.fEnumCookie.fCurrentPix = slim_pix_nil;
		iself->fFrame.fFC.uForin.fEnumCookie.fEnumData = 0;
		iself->fFrame.fPC++;
	}
}

static void
TJSThread_BranchEnumerate(TJSThread self, iTJSThread *iself, TJSCode *in_code)
{
	slim_int err;
	TFixedString id;
	TJSString ts;
	TJSObject enum_obj, base;
	TJSValue v;

	enum_obj = iself->fFrame.fFC.uForin.fEnumObj;
	if (enum_obj) {
		err = TJSObject_InvokeEnumerate(self, enum_obj, &iself->fFrame.fFC.uForin.fEnumCookie, &id);
		switch (err) {
		case SLIM_E_OK:
			/* success to get a next property */
			base = iself->fFrame.fFC.uForin.fBaseObj;
			ts = JSString_NewFS(id);
			TFixedString_Delete(id);
			if (ts) {
				TJSValue_SetJS(&v, ts);
				if (TJSObject_InvokePut(self, base, iself->fFrame.fFC.uForin.fEnumID, &v)) {
					iself->fFrame.fPC++;
				}
				SLIM_ASSERT(!TJSThread_CheckBreakProgress(self)); /* Ugh!: wouldblock */
				TJSString_Delete(ts);
			} else {
				TJSThread_SetMemoryError(self);
			}
			return;
		case SLIM_E_NOTFOUND:
			break;
		default:
			SLIM_ASSERT(slim_false);
			/* fall through */
		case SLIM_E_NOMEM:
		case SLIM_E_WOULDBLOCK:
		case SLIM_E_IOSLEEP:
		case SLIM_E_EXCEPTION:
			return;
		}
	}
	/* no more property */
	TJSThread_BranchJmp(self, iself, in_code->uAddr.fAddr, in_code->uAddr.fDepth);
	TJSRegArray_MakeEmpty(&iself->fFrame.fReg);
}

static void
TJSThread_BranchWith(TJSThread self, iTJSThread *iself)
{
	slim_int len;
	TJSScope scope;
	TJSObject obj;
	TJSValue v;

	len = TJSRegArray_Length(&iself->fFrame.fReg);
	SLIM_ASSERT(len >= 1);

	TJSRegArray_GetItem(&iself->fFrame.fReg, len - 1, &v);
	obj = JSObject_NewVal(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK, &v);
	if (!obj)
		return;
	TJSValue_Delete(&v);
	TJSRegArray_RemoveLast(&iself->fFrame.fReg);

	scope = JSScope_New(obj, iself->fFrame.fScope);
	if (!scope) {
		TJSObject_GCUnlock(iself->fClass, obj);
		TJSThread_SetMemoryError(self);
		return;
	}

	if (TJSFrameArray_Append(&iself->fStack, &iself->fFrame) == -1) {
		TJSObject_GCUnlock(iself->fClass, obj);
		TJSScope_Delete(scope);
		TJSThread_SetMemoryError(self);
	} else {
		iself->fFrame.fFCType = JS_F_WITH;
		iself->fFrame.fScope = scope;
	}
}

/*
	in_l1	catch label
	in_l2	finally label
 */

static void
TJSThread_BranchTry(TJSThread self, iTJSThread *iself, TJSAddr in_catch, TJSAddr in_fin)
{
	if (TJSFrameArray_Append(&iself->fStack, &iself->fFrame) == -1) {
		TJSThread_SetMemoryError(self);
		return;		
	}
	iself->fFrame.fFCType = JS_F_TRY;
	iself->fFrame.fFC.uTry.fCatch = in_catch;
	iself->fFrame.fFC.uTry.fFinally = in_fin;
	iself->fFrame.fFC.uTry.fCType = JS_C_NORMAL;
	SLIM_ASSERT(iself->fCType == JS_C_NORMAL);
}

static void
TJSThread_BranchCatch(TJSThread self, iTJSThread *iself, TJSCode *in_code)
{
	TJSObject obj;
	TJSScope scope;
	slim_bool b;

	SLIM_ASSERT(iself->fFrame.fFCType == JS_F_TRY);
	if (iself->fCType == JS_C_THROW) {
		iself->fFrame.fFCType = JS_F_CATCH;
		obj = JSObjectObject_New(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK);
		if (!obj)
			return;
		b = TJSObject_Put(self, obj, in_code->uID.fID, iTJSThread_CValue(iself), JS_A_DONTDELETE);
		TJSThread_DeleteCValue(self);
		if (!b)
			goto memory_error2;
		scope = JSScope_New(obj, iself->fFrame.fScope);
		if (!scope) {
			TJSThread_SetMemoryError(self);
			goto memory_error2;
		}
		iself->fFrame.fScope = scope;
		iself->fCType = JS_C_NORMAL;
	} else {
		SLIM_ASSERT(iself->fCType == JS_C_NORMAL);
		/* Set a result of try */
		iself->fFrame.fFC.uTry.fCType = JS_C_NORMAL;
		/* If throw is not executed, jump finally. */
		iTJSThread_JmpLabel(iself, iself->fFrame.fFC.uTry.fFinally);
		iself->fFrame.fPC--;
	}
	return;

memory_error2:
	TJSObject_GCUnlock(iself->fClass, obj);
}

static void
TJSThread_BranchFinally(TJSThread self, iTJSThread *iself)
{
	TJSScope scope;

	if (iself->fFrame.fFCType == JS_F_TRY) {
	} else if (iself->fFrame.fFCType == JS_F_CATCH) {
		TJSObject_GCUnlock(iself->fClass, TJSScope_Head(iself->fFrame.fScope));
		scope = TJSScope_Tail(iself->fFrame.fScope);
		TJSScope_Delete(iself->fFrame.fScope);
		iself->fFrame.fScope = scope;
	}
	iself->fFrame.fFCType = JS_F_FINALLY;
}

static void
TJSThread_IncPC(TJSThread self, iTJSThread *iself)
{
	iself->fFrame.fPC++;
}

static void
TJSThread_BranchCase(TJSThread self, iTJSThread *iself, TJSAddr in_label)
{
	slim_int len;
	slim_bool b;
	TJSRegArray *reg;
	TJSValue *vp0, *vp1, *top;

	reg = &iself->fFrame.fReg;
	len = TJSRegArray_Length(reg);
	SLIM_ASSERT(len >= 2);
	top = TJSRegArray_LocateTop(reg);
	vp0 = &top[-2];
	vp1 = &top[-1];
	b = TJSValue_strictEqual(vp0, vp1, slim_nil);
	TJSRegArray_UnlocateTop(reg);
	if (b) {
		TJSThread_BranchJmp(self, iself, in_label, 0);
		TJSRegArray_MakeEmpty(reg);
	} else {
		TJSThread_IncPC(self, iself);
		TJSRegArray_TidyLast(reg);
	}
}

static slim_bool
TJSThread_BranchBinaryOperatorDot1(TJSThread self, iTJSThread *iself, TFixedString in_id)
{
	TJSValue result, *vp;
	TJSObject obj;
	TJSRegArray *reg;
	slim_bool ok;

	reg = &iself->fFrame.fReg;
	SLIM_ASSERT(TJSRegArray_Length(reg) >= 1);
	vp = TJSRegArray_LockLast(reg);
	switch (iself->fFrame.fInstructionState) {
	default: SLIM_ASSERT(slim_false);
	case JS_INST_STATE_INIT:
		if (TJSValue_IsObj(vp)) {
			ok = TJSThread_InvokeGet(self, TJSValue_Obj(vp), in_id, &result);
			if (!ok) {
				TJSRegArray_UnlockLast(reg);
				if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
					iself->fFrame.fInstructionState = JS_INST_STATE_BINARYOPERATORDOT1;
				return slim_false;
			}
			TJSValue_Move(vp, &result);
		} else {
			SLIM_ASSERT(iself->fFrame.fInstructionState == JS_INST_STATE_INIT);
			/* New a wrapper object if vp isn't an object. */
			obj = JSObject_NewVal(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK, vp);
			if (!obj) {
				TJSRegArray_UnlockLast(reg);
				return slim_false;
			}
			ok = TJSThread_InvokeGet(self, obj, in_id, &result);
			TJSObject_GCUnlock(iself->fClass, obj);
			if (!ok) {
				if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER) {
					iself->fFrame.fInstructionState = JS_INST_STATE_BINARYOPERATORDOT1;
				}
				TJSRegArray_UnlockLast(reg);
				return slim_false;
			}
			TJSValue_Delete(vp);
			TJSValue_Move(vp, &result);
			/* Finalize a temporary wrapper object */
			TJSObject_InvokeFinalize(iself->fClass, obj);
		}
		break;
	case JS_INST_STATE_BINARYOPERATORDOT1:
		TJSValue_Delete(vp);
		TJSThread_MoveInternalReturnValue(self, iself, vp);
		iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
		break;
	}
	TJSRegArray_UnlockLast(reg);
	return slim_true;
}

static TJSObject
TJSScope_LastObj(TJSScope in_scope)
{
	TJSScope scope, last;

	SLIM_ASSERT(in_scope);
	last = slim_nil;
	scope = in_scope;
	while(scope) {
		last = scope;
		scope = TJSScope_Tail(scope);
	}
	if (last) {
		return TJSScope_Head(last);
	} else {
		SLIM_ASSERT(slim_false);
		return slim_nil;
	}
}

static slim_bool
TJSThread_BranchBinarySimpleAssignOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg)
{
	slim_int err;
	TJSCanPutInfo canput;
	TFixedString id;
	TJSObject obj;
	TJSValue *vp1, *top;
	js_method_put method_put;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 4);

	top = TJSRegArray_LockTop(in_reg);
	switch (iself->fFrame.fInstructionState) {
	default: SLIM_ASSERT(slim_false);
	case JS_INST_STATE_INIT:
	case JS_INST_STATE_ASSIGN1:
		/* ... [obj] [id] [] [value] */
		SLIM_VERIFY(TJSRegArray_GetItemRef(in_reg, TJSRegArray_Length(in_reg) - 4, &obj, &id));
		if (!obj)
			obj = TJSScope_LastObj(iself->fFrame.fScope);

		vp1 = &top[-1];
#ifdef SLIM_CONFIG_JS_DEBUG
		if (!JSDebug_ThreadNotifyAssign(self, iself, obj, id, vp1)) {
			TJSRegArray_UnlockTop(in_reg);
			return slim_false;
		}
#endif
		if (iself->fFrame.fInstructionState == JS_INST_STATE_INIT) {
			/* Save original value to top[-2] */
			SLIM_ASSERT(TJSValue_IsUndefined(&top[-2]));
			TJSValue_Use(vp1, &top[-2]);
			iself->fFrame.fInstructionState = JS_INST_STATE_ASSIGN1;
		}
		err = TJSObject_InvokeCanPut(self, obj, id, &canput);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP ||
				err == SLIM_E_EXCEPTION || err == SLIM_E_NOMEM);
			TJSRegArray_UnlockTop(in_reg);
			return slim_false;
		}
		if (canput.fAttrFlag & JS_A_GETTERSETTER) {
			if (canput.fSetterObject != slim_nil) {
				TJSThread_RequestSetter(self, obj, canput.fSetterObject, vp1);
				iself->fFrame.fInstructionState = JS_INST_STATE_ASSIGN2;
				TJSRegArray_UnlockTop(in_reg);
				return slim_false;
			}
			/* normal assign */
		}
		if (canput.fAttrFlag & JS_A_READONLY)
			break;
		if ((canput.fAttrFlag & JS_A_CANPUT_TOXXX_MASK) == JS_A_TOSTRING) {
			if (TJSValue_IsObj(vp1)) {
				TJSRegArray_UnlockTop(in_reg);
				/* call obj.toString() */
				return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_STRING);
			}
		} else if ((canput.fAttrFlag & JS_A_CANPUT_TOXXX_MASK) == JS_A_TONUMBER) {
			if (TJSValue_IsObj(vp1)) {
				TJSRegArray_UnlockTop(in_reg);
				/* call obj.valueOf() */
				return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NUMBER);
			}
		}
		/* obj.id = stk[-1]; */
		SLIM_ASSERT(TJSValue_IsOperand(vp1));
		method_put = TJSObject_Class(classe, obj)->fPut;
		SLIM_ASSERT(method_put != slim_nil);
		if (!(*method_put)(self, obj, id, vp1, canput.fAttrFlag & JS_A_HOST) ||
			iTJSThread_CheckBreakProgress(iself)) {
			TJSRegArray_UnlockTop(in_reg);
			return slim_false;
		}
		break;
	case JS_INST_STATE_ASSIGN2:
		TJSThread_TidyInternalReturnValue(self, iself);
		break;
	}

	/* stk[-4] = stk[-2] and remove stk[-3, -2, -1] */
#if 0
	TJSValue_Delete(&top[-4]);
#endif
	TJSValue_Move(&top[-4], &top[-2]);
	TJSValue_Delete(&top[-1]);
	TJSValue_Delete(&top[-3]);
	TJSRegArray_UnlockTop(in_reg);
	TJSRegArray_RemoveLastN(in_reg, 3);
	return slim_true;
}

static slim_bool
TJSThread_BranchInOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg)
{
	TJSValue *top;
	TFixedString fs;
	slim_bool b;

	top = TJSRegArray_LockTop(in_reg);
	/* expression => string in object */
	/* stk => ... [string] [object] */
	/* The first arg is string (== top[-2]) */
	/* The second arg is object (== top[-1]) */

	if (!TJSValue_IsObj(&top[-1])) {
		TJSRegArray_UnlockTop(in_reg);
		TJSThread_SetTypeError_In(self);
		return slim_false;
	} else if (TJSValue_IsObj(&top[-2])) {
		TJSRegArray_UnlockTop(in_reg);
		return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 2, JS_HINT_STRING);
	}
	fs = TJSValue_MakeFixedString(&top[-2]);
	if (!fs) {
		TJSRegArray_UnlockTop(in_reg);
		TJSThread_SetMemoryError(self);
		return slim_false;
	} else {
		b = TJSObject_InvokeHasProperty(self, TJSValue_Obj(&top[-1]), fs, JS_HASPROP_NONE);
		TFixedString_Delete(fs);
		if (TJSThread_CheckBreakProgress(self)) {
			TJSRegArray_UnlockTop(in_reg);
			return slim_false;
		}
		TJSValue_Delete(&top[-2]);
		TJSValue_Delete(&top[-1]);
		/* result */
		TJSValue_SetBool(&top[-2], b);
		TJSRegArray_UnlockTop(in_reg);
		TJSRegArray_RemoveLast(in_reg);
		return slim_true;
	}
}

static slim_bool
TJSThread_BranchInstanceofOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg)
{
	TJSValue *top;
	slim_bool b;

	top = TJSRegArray_LockTop(in_reg);
	/* object instanceof function */
	/* stk => ... [object] [function] */
	/*             top[-2]  top[-1]   */

	if (!TJSValue_IsObj(&top[-1]) ||
		(TJSObject_Class(iself->fClass, TJSValue_Obj(&top[-1]))->fHasInstance == slim_nil)) {
		/* If top[-1] doesn't have a [[HasInstace]] method, ecma3a throw a TypeError.
		However, Mozilla returns a false. */
		TJSRegArray_UnlockTop(in_reg);
		TJSThread_SetTypeError_Instanceof(self);
		return slim_false;
	}
	b = TJSFunctionObject_InvokeHasInstance(self, TJSValue_Obj(&top[-1]), &top[-2]);
	if (TJSThread_CheckBreakProgress(self)) {
		TJSRegArray_UnlockTop(in_reg);
		return slim_false;
	}
	TJSValue_Delete(&top[-2]);
	TJSValue_Delete(&top[-1]);
	/* result */
	TJSValue_SetBool(&top[-2], b);
	TJSRegArray_UnlockTop(in_reg);
	TJSRegArray_RemoveLast(in_reg);
	return slim_true;
}

static slim_bool
TJSThread_BranchDotOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg)
{
	TJSValue *top, *arg0, *arg1, result;
	TJSObject obj;
	TFixedString id;
	slim_bool ok;

	top = TJSRegArray_LockTop(in_reg);
	/* object . string */
	arg0 = &top[-2];
	arg1 = &top[-1];

	if (TJSValue_IsUndefined(arg0) || TJSValue_IsNull(arg0)) {
		TJSRegArray_UnlockTop(in_reg);
		TJSThread_SetTypeError_NullDot(self, arg0, arg1);
		return slim_false;
	} else if (TJSValue_IsObj(arg1)) {
		TJSRegArray_UnlockTop(in_reg);
		return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_STRING);
	}
	switch (iself->fFrame.fInstructionState) {
	default: SLIM_ASSERT(slim_false);
	case JS_INST_STATE_INIT:
		if (TJSValue_IsObj(arg0) && TJSValue_IsLID(arg1)) {
			ok = TJSThread_InvokeGet(self, TJSValue_Obj(arg0), TJSValue_LID(arg1), &result);
			if (!ok) {
				TJSRegArray_UnlockLast(in_reg);
				if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
					iself->fFrame.fInstructionState = JS_INST_STATE_DOTOPERATOR;
				return slim_false;
			}
		} else {
			/* New a wrapper object if arg0 isn't an object. */
			obj = JSObject_NewVal(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK, arg0);
			if (!obj) {
				TJSRegArray_UnlockTop(in_reg);
				return slim_false;
			}
			id = TJSValue_MakeFixedString(arg1);
			if (!id) {
				TJSRegArray_UnlockTop(in_reg);
				TJSObject_GCUnlock(iself->fClass, obj);
				TJSThread_SetMemoryError(self);
				return slim_false;
			}
			ok = TJSThread_InvokeGet(self, obj, id, &result);
			TJSObject_GCUnlock(iself->fClass, obj);
			TFixedString_Delete(id);
			if (!ok) {
				TJSRegArray_UnlockTop(in_reg);
				if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
					iself->fFrame.fInstructionState = JS_INST_STATE_DOTOPERATOR;
				return slim_false;
			}
			if (!TJSValue_IsObj(arg0)) {
				/* Finalize a temporary wrapper object */
				TJSObject_InvokeFinalize(iself->fClass, obj);
			}
		}
		break;
	case JS_INST_STATE_DOTOPERATOR:
		TJSThread_MoveInternalReturnValue(self, iself, &result);
		iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
		break;
	}
	TJSValue_Delete(arg1);
	TJSValue_Delete(arg0);
	/* result */
	TJSValue_Move(&top[-2], &result);
	TJSRegArray_UnlockTop(in_reg);
	TJSRegArray_RemoveLast(in_reg);
	return slim_true;
}

static slim_bool
TJSThread_BranchDotRefOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg)
{
	TJSValue *top, *arg0, *arg1, value;
	TJSObject obj;
	TFixedString id;
	TJSStringObjectPoolItem *item;

	top = TJSRegArray_LockTop(in_reg);
	/* object . string ( = ...) */
	arg0 = &top[-2];
	arg1 = &top[-1];

	if (TJSValue_IsUndefined(arg0) || TJSValue_IsNull(arg0)) {
		TJSRegArray_UnlockTop(in_reg);
		TJSThread_SetTypeError_NullDot(self, arg0, arg1);
		return slim_false;
	} else if (TJSValue_IsObj(arg1)) {
		TJSRegArray_UnlockTop(in_reg);
		return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_STRING);
	}

	/*	Create wrapping objects and convert values to IDs. 
		For example, convert "abc"["length"] to String("abc").length */
	if (!TJSValue_IsObj(arg0)) {
		if (TJSValue_IsString(arg0)) {
			item = &iself->fJSStringObjectPool[JSTHREAD_STRINGPOOL_HASH(TJSValue_JS(arg0))];
#ifdef SLIM_CONFIG_JS_DEBUG
			item->fDebugCount++;
#endif
			if (TJSValue_JS(arg0) == item->fJSString) {
				obj = item->fJSStringObject;
				item->fJSString = slim_nil;
				item->fJSStringObject = slim_nil;
				TJSObject_GCLock(iself->fClass, obj);
			} else {
				obj = JSStringObject_NewJS(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK|JS_OBJ_WRAPPER, TJSValue_JS(arg0));
				if (!obj) {
					TJSRegArray_UnlockTop(in_reg);
					return slim_false;
				}
			}
		} else {
			obj = JSObject_NewVal(self, iself->fFrame.fContextObject, JS_OBJ_GCLOCK, arg0);
			if (!obj) {
				TJSRegArray_UnlockTop(in_reg);
				return slim_false;
			}
		}
		TJSValue_Delete(arg0);
		TJSValue_SetObj(arg0, iself->fClass, obj);
		TJSObject_GCUnlock(iself->fClass, obj);
	}
	if (!TJSValue_IsLID(arg1)) {
		id = TJSValue_MakeFixedString(arg1);
		if (!id) {
			TJSRegArray_UnlockTop(in_reg);
			TJSThread_SetMemoryError(self);
			return slim_false;
		}
		TJSValue_Delete(arg1);
		TJSValue_SetLID(arg1, id);
	}
	TJSRegArray_UnlockTop(in_reg);
	TJSValue_SetUndefined(&value);
	if (TJSRegArray_Put(self, in_reg, &value) < 0)
		return slim_false;
	return slim_true;
}

/*
	return true		=>	normal end
	return false	=>	exception
*/

static slim_bool
TJSThread_BranchBinaryOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg, TJSCode *in_code)
{
	TJSValue dst, *top, v2, v1;

	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 2);	/* stk => ... [value1] [value2] */
	top = TJSRegArray_LocateTop(in_reg);
	TJSValue_ShallowCopy(&v2, &top[-2]); /* The first arg */
	TJSValue_ShallowCopy(&v1, &top[-1]); /* The second arg */
	TJSRegArray_UnlocateTop(in_reg);

	/* object conversion */
	switch(in_code->uBase.fType) {
	case JS_OPRTR_COMMA:
	case JS_OPRTR_STRICTINEQUAL:
	case JS_OPRTR_STRICTEQUAL:
		break;

	case JS_OPRTR_INEQUAL:
	case JS_OPRTR_EQUAL:
		/* If both arguments are objects, ToPrimitive aren't called. */
		if (TJSValue_IsObj(&v2) && (TJSValue_IsString(&v1) || TJSValue_IsNumber(&v1) || TJSValue_IsBool(&v1))) {
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 2, JS_HINT_NOHINT);
		} else if ((TJSValue_IsString(&v2) || TJSValue_IsNumber(&v2) || TJSValue_IsBool(&v2)) && TJSValue_IsObj(&v1)) {
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NOHINT);
		}
		break;

	case JS_OPRTR_ADDITION:
		if (TJSValue_IsObj(&v2)) {
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 2, JS_HINT_NOHINT);
		} else if (TJSValue_IsObj(&v1)) {
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NOHINT);
		}
		break;

	case JS_OPRTR_SUBTRACTION:
	case JS_OPRTR_MULTIPLICATION:
	case JS_OPRTR_DIVISION:
	case JS_OPRTR_REMAINDER:
	case JS_OPRTR_LEFTSHIFT:
	case JS_OPRTR_RIGHTSHIFT:
	case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
	case JS_OPRTR_LESS:
	case JS_OPRTR_LESSEQUAL:
	case JS_OPRTR_GREATER:
	case JS_OPRTR_GREATEREQUAL:
	case JS_OPRTR_BITWISEXOR:
	case JS_OPRTR_BITWISEOR:
	case JS_OPRTR_BITWISEAND:
		if (TJSValue_IsObj(&v2)) {
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 2, JS_HINT_NUMBER);
		} else if (TJSValue_IsObj(&v1)) {
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NUMBER);
		}
		break;

	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(self);
		return slim_false;
	}

	/* apply operator */
	SLIM_ASSERT(TJSValue_IsOperand(&v2) && TJSValue_IsOperand(&v1));
	/* stk[-2] = stk[-2] @ stk[-1], remove stk[-1] */
	if (!TJSValue_ApplyBinaryOperator(self, in_code->uBase.fType, &v2, &v1, &dst)) {
		return slim_false;
	}
	top = TJSRegArray_LocateTop(in_reg);
	TJSValue_Delete(&top[-2]);
	TJSValue_ShallowCopy(&top[-2], &dst);
	TJSValue_Delete(&top[-1]);
	TJSRegArray_UnlocateTop(in_reg);
	TJSRegArray_RemoveLast(in_reg);
	return slim_true;
}

static void
TJSThread_BranchLeftArgForBinaryOperator(TJSThread self, iTJSThread *iself, TJSCode *in_left_code)
{
	TJSClass *classe = iself->fClass;
	TJSCode *right_code, *operator_code;
	TJSValue argv[2], result_value;
	slim_int argc, i;
	slim_bool b;

	argc = 0;
	if (!TJSThread_InvokeGetScope_V(self, iself->fFrame.fScope, &in_left_code->uID, &argv[0], &classe->fObjVisit)) {
		if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER) {
			iself->fFrame.fInstructionState = JS_INST_STATE_ID;
		}
		return;
	}
	argc++;
	iself->fFrame.fPC++;
	if (TJSValue_IsObj(&argv[0]))
		goto push_stack;
	right_code = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC, &iself->fCurrentThreadBuffer.fCodeVisit);
	switch(right_code->uBase.fType) {
	case JS_PRM_ID:
		if (!TJSThread_InvokeGetScope_V(self, iself->fFrame.fScope, &right_code->uID, &argv[1], &classe->fObjVisit)) {
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER) {
				iself->fFrame.fInstructionState = JS_INST_STATE_ID;
			}
			goto push_stack;
		}
		break;
	case JS_PRM_NAN:
	case JS_PRM_POSITIVEINFINITY:
	case JS_PRM_NEGATIVEINFINITY:
	case JS_PRM_DOUBLE:
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
	case JS_PRM_UNDEFINED:
	case JS_PRM_NULL:
	case JS_PRM_BOOL:
	case JS_PRM_STRING:
		TJSValue_Use(TJSCode_Value(right_code), &argv[1]);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	argc++;
	iself->fFrame.fPC++;
	if (TJSValue_IsObj(&argv[1]))
		goto push_stack;
	operator_code = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC, &iself->fCurrentThreadBuffer.fCodeVisit);

	TJSValue_ApplyBinaryOperator(self, operator_code->uBase.fType, &argv[0], &argv[1], &result_value);
	TJSValue_Delete(&argv[0]);
	TJSValue_Delete(&argv[1]);
	if (!(operator_code->uFlag.fFlag & SLIM_JSCODE_FLAG_JTJF)) {
		if (TJSRegArray_Append(&iself->fFrame.fReg, &result_value) < 0) {
			TJSValue_Delete(&result_value);
			TJSThread_SetMemoryError(self);
			return;
		}
		iself->fFrame.fReg.fDVCookie = 0;
		iself->fFrame.fPC++;
		return;
	} else {
		iself->fFrame.fReg.fDVCookie = 0;
		iself->fFrame.fPC++;
		operator_code = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC, &iself->fCurrentThreadBuffer.fCodeVisit);
		SLIM_ASSERT((operator_code->uID.fType == JS_INST_JT) || (operator_code->uID.fType == JS_INST_JF));
		b = TJSValue_ToBoolean(&result_value);
		TJSValue_Delete(&result_value);
		if (operator_code->uID.fType == JS_INST_JF)
			b = !b;
		if (b) {
			TJSThread_BranchJmp(self, iself, operator_code->uAddr.fAddr, operator_code->uAddr.fDepth);
			TJSRegArray_MakeEmpty(&iself->fFrame.fReg);
			return;
		} else {
			iself->fFrame.fPC++;
			return;
		}
	}

push_stack:
	if (TJSRegArray_AppendN(&iself->fFrame.fReg, &argv[0], argc) < 0) {
		for(i = 0; i < argc; i++)
			TJSValue_Delete(&argv[i]);
		TJSThread_SetMemoryError(self);
		return;
	}
	return;
}

static void
TJSThread_BranchID(TJSThread self, iTJSThread *iself, TJSCode *in_code)
{
	TJSValue result;
	TJSClass *classe = iself->fClass;

	switch (iself->fFrame.fInstructionState) {
	default:
	case JS_INST_STATE_INIT:
		if (in_code->uID.fIDFlag & SLIM_JSCODE_FLAG_BO_1) {
			TJSThread_BranchLeftArgForBinaryOperator(self, iself, in_code);
			return;
		}
		if (!TJSThread_InvokeGetScope_V(self, iself->fFrame.fScope, &in_code->uID, &result, &classe->fObjVisit)) {
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER) {
				iself->fFrame.fInstructionState = JS_INST_STATE_ID;
			}
			return;
		}
		break;
	case JS_INST_STATE_ID:
		TJSThread_MoveInternalReturnValue(self, iself, &result);
		iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
		break;
	}
	if (TJSRegArray_Append(&iself->fFrame.fReg, &result) < 0) {
		TJSValue_Delete(&result);
		TJSThread_SetMemoryError(self);
		return;
	}
	iself->fFrame.fPC++;
}

static slim_bool
TJSThread_BranchBinaryCompoundAssignOperator(TJSThread self, iTJSThread *iself,
											 TJSRegArray *in_reg, TJSCode *in_code)
{
	TJSClass *classe = iself->fClass;
	TFixedString id;
	TJSObject obj;
	TJSValue *vp1, *vp2, v0, dst, *top;

	SLIM_ASSERT(TJSCode_IsAssign(in_code->uBase.fType) && in_code->uBase.fType != JS_OPRTR_ASSIGN);
	SLIM_ASSERT(TJSRegArray_Length(in_reg) >= 4);

	/* 'obj.id += y' => ... [obj] [id] [undefined] [value of y] */
	top = TJSRegArray_LockTop(in_reg);
	SLIM_VERIFY(TJSRegArray_GetItemRef(in_reg, TJSRegArray_Length(in_reg) - 4, &obj, &id));
	vp2 = &top[-2];	/* The first arg */
	vp1 = &top[-1];	/* The second arg */

	switch (iself->fFrame.fInstructionState) {
	case JS_INST_STATE_INIT:
		break;
	case JS_INST_STATE_COMPOUNDASSIGN_GET:
		goto get;
	case JS_INST_STATE_COMPOUNDASSIGN_CONVERT:
		goto convert;
	case JS_INST_STATE_COMPOUNDASSIGN_PUT:
		goto put;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	/* stk[-2] = obj.id */
	if (iself->fFrame.fInstructionState != JS_INST_STATE_COMPOUNDASSIGN_GET) {
		SLIM_ASSERT(TJSValue_IsUndefined(vp2));
		if (!TJSThread_InvokeGetValue_V(self, obj, id, &v0, &classe->fObjVisit)) {
			TJSRegArray_UnlockTop(in_reg);
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
				iself->fFrame.fInstructionState = JS_INST_STATE_COMPOUNDASSIGN_GET;
			return slim_false;
		}
		TJSValue_Move(vp2, &v0);
	} else {
get:
		TJSThread_MoveInternalReturnValue(self, iself, vp2);
	}

convert:
	/* object conversion */
	switch(in_code->uBase.fType) {
	case JS_OPRTR_ADDITIONASSIGN:
		if (TJSValue_IsObj(vp2)) {
			TJSRegArray_UnlockTop(in_reg);
			iself->fFrame.fInstructionState = JS_INST_STATE_COMPOUNDASSIGN_CONVERT;
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 2, JS_HINT_NOHINT);
		} else if (TJSValue_IsObj(vp1)) {
			TJSRegArray_UnlockTop(in_reg);
			iself->fFrame.fInstructionState = JS_INST_STATE_COMPOUNDASSIGN_CONVERT;
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NOHINT);
		}
		break;

	case JS_OPRTR_SUBTRACTIONASSIGN:
	case JS_OPRTR_MULTIPLICATIONASSIGN:
	case JS_OPRTR_DIVISIONASSIGN:
	case JS_OPRTR_REMAINDERASSIGN:
	case JS_OPRTR_LEFTSHIFTASSIGN:
	case JS_OPRTR_RIGHTSHIFTASSIGN:
	case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
	case JS_OPRTR_BITWISEXORASSIGN:
	case JS_OPRTR_BITWISEORASSIGN:
	case JS_OPRTR_BITWISEANDASSIGN:
		if (TJSValue_IsObj(vp2)) {
			TJSRegArray_UnlockTop(in_reg);
			iself->fFrame.fInstructionState = JS_INST_STATE_COMPOUNDASSIGN_CONVERT;
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 2, JS_HINT_NUMBER);
		} else if (TJSValue_IsObj(vp1)) {
			TJSRegArray_UnlockTop(in_reg);
			iself->fFrame.fInstructionState = JS_INST_STATE_COMPOUNDASSIGN_CONVERT;
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NUMBER);
		}
		break;

	default:
		SLIM_ASSERT(slim_false);
		TJSRegArray_UnlockTop(in_reg);
		TJSThread_SetFatalError(self);
		return slim_false;
	}

	/* apply assignment operator */

	/* stk[-1] = stk[-2] @ stk[-1]; */
	SLIM_ASSERT(TJSValue_IsOperand(vp1));
	if (!TJSValue_ApplyBinaryOperator(self, in_code->uBase.fType, vp2, vp1, &dst)) {
		TJSRegArray_UnlockTop(in_reg);
		return slim_false;
	}
	TJSValue_Delete(vp1);
	TJSValue_Move(vp1, &dst);

	/* obj.id = stk[-1]; */
	SLIM_ASSERT(TJSValue_IsOperand(vp1));
	if (!obj) {
		obj = TJSScope_LastObj(iself->fFrame.fScope);
	}
	if (iself->fFrame.fInstructionState != JS_INST_STATE_COMPOUNDASSIGN_PUT) {
		if (!TJSThread_InvokePut(self, obj, id, vp1)) {
			TJSRegArray_UnlockTop(in_reg);
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTSETTER)
				iself->fFrame.fInstructionState = JS_INST_STATE_COMPOUNDASSIGN_PUT;
			return slim_false;
		}
	} else {
put:
		TJSThread_TidyInternalReturnValue(self, iself);
	}
	JSDebug_NotifyAssign(self, iself, in_code, obj, id, vp1);

	/* stk[-4] = stk[-1] and remove stk[-3, -2, -1] */
#if 0
	TJSValue_Delete(&top[-4]);
#endif
	TJSValue_ShallowCopy(&top[-4], &top[-1]);
	TJSValue_Delete(&top[-3]);
	TJSValue_Delete(&top[-2]);
	TJSRegArray_UnlockTop(in_reg);
	TJSRegArray_RemoveLastN(in_reg, 3);
	return slim_true;
}

/* delete */

static void
TJSThread_BranchDelete(TJSThread self, TJSRegArray *in_reg, slim_int in_flag)
{
	slim_int len;
	TJSValue *vp1, *vp3, *top;
	TJSObject obj;
	TFixedString id;
	slim_bool b;

	if (in_flag & SLIM_JSCODE_FLAG_REFERENCE) {
		len = TJSRegArray_Length(in_reg);
		SLIM_ASSERT(len >= 3);	/* ... [obj] [id] [undefined] */
		SLIM_VERIFY(TJSRegArray_GetItemRef(in_reg, len - 3, &obj, &id));
		/* delete o.x */
		if (!obj) {
			b = slim_true;
		} else {
			b = TJSObject_InvokeDelete(self, obj, id);
		}
		/* stk[-3] = dst */
		top = TJSRegArray_LocateTop(in_reg);
		vp3 = &top[-3];
#if 0
		TJSValue_Delete(vp3);
#endif
		TJSValue_SetBool(vp3, b);
		TJSValue_Delete(&top[-1]);
		TJSValue_Delete(&top[-2]);
		TJSRegArray_UnlocateTop(in_reg);
		/* remove stk[-1], stk[-2] */
		TJSRegArray_RemoveLastN(in_reg, 2);
	} else {
		vp1 = TJSRegArray_LocateLast(in_reg);
		SLIM_ASSERT(TJSValue_IsOperand(vp1));
		TJSValue_Delete(vp1);
		TJSValue_SetBool(vp1, slim_true);
		TJSRegArray_UnlocateLast(in_reg);
	}
}

static slim_bool
TJSThread_BranchTypeof(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg, slim_int in_flag)
{
	slim_int len;
	TJSValue *vp1, *vp3, *top, result;
	TJSString s;
	TJSObject obj;
	TFixedString id;
	slim_bool ok;
	slim_char *type;

	if (in_flag & SLIM_JSCODE_FLAG_REFERENCE) {
		switch (iself->fFrame.fInstructionState) {
		default: SLIM_ASSERT(slim_false);
		case JS_INST_STATE_INIT:
			len = TJSRegArray_Length(in_reg);
			SLIM_ASSERT(len >= 3);	/* ... [obj] [id] [undefined] */
			SLIM_VERIFY(TJSRegArray_GetItemRef(in_reg, len - 3, &obj, &id));
			/* typeof obj.id */
			if (!obj) {
				TJSValue_SetUndefined(&result);
			} else {
				ok = TJSThread_InvokeGet(self, obj, id, &result);
				if (!ok) {
					if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
						iself->fFrame.fInstructionState = JS_INST_STATE_TYPEOF;
					return slim_false;
				}
			}
			break;
		case JS_INST_STATE_TYPEOF:
			TJSThread_MoveInternalReturnValue(self, iself, &result);
			iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
			break;
		}
		type = TJSValue_TypeCSLength(&result, &len);
		s = JSString_NewSS(type, len);
		TJSValue_Delete(&result);
		if (!s) {
			TJSThread_SetMemoryError(self);
			return slim_false;
		}
		/* stk[-3] = dst */
		top = TJSRegArray_LocateTop(in_reg);
		vp3 = &top[-3];
#if 0
		TJSValue_Delete(vp3);
#endif
		TJSValue_SetJS(vp3, s);
		/* remove stk[-1], stk[-2] */
		TJSValue_Delete(&top[-1]);
		TJSValue_Delete(&top[-2]);
		TJSRegArray_UnlocateTop(in_reg);
		TJSRegArray_RemoveLastN(in_reg, 2);
		return slim_true;
	} else {
		vp1 = TJSRegArray_LockLast(in_reg);
		SLIM_ASSERT(TJSValue_IsOperand(vp1));

		type = TJSValue_TypeCSLength(vp1, &len);
		s = JSString_NewSS(type, len);
		if (!s) {
			TJSRegArray_UnlockLast(in_reg);
			TJSThread_SetMemoryError(self);
			return slim_false;
		}
		TJSValue_Delete(vp1);
		TJSValue_SetJS(vp1, s);
		TJSRegArray_UnlockLast(in_reg);
		return slim_true;
	}
}

/*	++, --	*/

struct TJSUnaryAssignInfo_ {
	TJSCode *fCode;
	TJSContext fContext;
};
typedef struct TJSUnaryAssignInfo_ TJSUnaryAssignInfo;


static slim_int
JSThread_ApplyUnaryAssignOperator(TJSValue *inout_value, slim_int in_attribute, slim_opaque in_userdata, TJSValue *out_result)
{
	TJSValue v;
	TJSUnaryAssignInfo *info = (TJSUnaryAssignInfo *)in_userdata;

	if (TJSValue_IsNumber(inout_value) && !(in_attribute & JS_A_READONLY)) {
		switch(info->fCode->uBase.fType) {
		case JS_OPRTR_PREINCREMENT:
			TJSValue_SetInt(&v, 1);
			TJSValue_additionNumber(inout_value, &v, info->fContext, inout_value);
			TJSValue_Use(inout_value, out_result);
			break;
		case JS_OPRTR_PREDECREMENT:
			TJSValue_SetInt(&v, -1);
			TJSValue_additionNumber(inout_value, &v, info->fContext, inout_value);
			TJSValue_Use(inout_value, out_result);
			break;
		case JS_OPRTR_POSTINCREMENT:
			TJSValue_Use(inout_value, out_result);
			TJSValue_SetInt(&v, 1);
			TJSValue_additionNumber(inout_value, &v, info->fContext, inout_value);
			break;
		case JS_OPRTR_POSTDECREMENT:
			TJSValue_Use(inout_value, out_result);
			TJSValue_SetInt(&v, -1);
			TJSValue_additionNumber(inout_value, &v, info->fContext, inout_value);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		return SLIM_E_OK;
	}
	return SLIM_E_NOTSUPPORTED;
}

static slim_bool
TJSThread_BranchUnaryAssignOperator(TJSThread self, iTJSThread *iself, TJSRegArray *in_reg, TJSCode *in_code)
{
	slim_int len, err;
	TJSValue *top, before, after, v, result;
	TJSObject obj;
	TFixedString id;
	slim_bool ok;

	SLIM_ASSERT(TJSCode_IsAssign(in_code->uBase.fType));

	len = TJSRegArray_Length(in_reg);
	SLIM_ASSERT(len >= 3);	/* ... [obj] [id] [undefined] */

	SLIM_VERIFY(TJSRegArray_GetItemRef(in_reg, len - 3, &obj, &id));
	/* ++x, --x, x++, x-- */
	SLIM_ASSERT(in_code->uBase.fType == JS_OPRTR_PREINCREMENT || in_code->uBase.fType == JS_OPRTR_PREDECREMENT ||
		in_code->uBase.fType == JS_OPRTR_POSTINCREMENT || in_code->uBase.fType == JS_OPRTR_POSTDECREMENT);

	switch (iself->fFrame.fInstructionState) {
	case JS_INST_STATE_INIT:
		break;
	case JS_INST_STATE_UNARYASSIGN_GET:
		top = TJSRegArray_LockTop(in_reg);
		goto get;
	case JS_INST_STATE_UNARYASSIGN_CONVERT:
		top = TJSRegArray_LockTop(in_reg);
		goto convert;
	case JS_INST_STATE_UNARYASSIGN_PUT1:
		top = TJSRegArray_LockTop(in_reg);
		TJSValue_ShallowCopy(&after, &top[-1]);
		goto put1;
	case JS_INST_STATE_UNARYASSIGN_PUT2:
		top = TJSRegArray_LockTop(in_reg);
		goto put2;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	if (obj) {
		TJSUnaryAssignInfo info;
		info.fCode = in_code;
		info.fContext = iself->fContext;
		err = TJSObject_InvokeApplyOperator(self, obj, id, JSThread_ApplyUnaryAssignOperator, (slim_opaque)&info, &result);
		if (err == SLIM_E_OK) {
			JSDebug_NotifyAssign(self, iself, in_code, obj, id, &result);
			top = TJSRegArray_LocateTop(in_reg);
			/* stk[-3] = result */
			TJSValue_ShallowCopy(&top[-3], &result);
			/* delete stk[-2] */
			TJSValue_Delete(&top[-2]);
			TJSRegArray_UnlocateTop(in_reg);
			TJSRegArray_RemoveLastN(in_reg, 2);
			return slim_true;
		}
	}
	top = TJSRegArray_LockTop(in_reg);
	if (iself->fFrame.fInstructionState != JS_INST_STATE_UNARYASSIGN_GET) {
		if (!TJSThread_InvokeGetValue_V(self, obj, id, &before, &iself->fClass->fObjVisit)) {
			TJSRegArray_UnlockTop(in_reg);
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
				iself->fFrame.fInstructionState = JS_INST_STATE_UNARYASSIGN_GET;
			return slim_false;
		}
		SLIM_ASSERT(TJSValue_IsUndefined(&top[-1]));
		TJSValue_Move(&top[-1], &before);
	} else {
get:
		SLIM_ASSERT(TJSValue_IsUndefined(&top[-1]));
		TJSThread_MoveInternalReturnValue(self, iself, &top[-1]);
	}
	iself->fFrame.fInstructionState = JS_INST_STATE_UNARYASSIGN_CONVERT;
convert:
	if (!TJSValue_IsNumber(&top[-1])) {
		TJSRegArray_UnlockTop(in_reg);
		ok = TJSRegArray_ToNumber(self, in_reg, len - 1, &before);
		if (!ok) {
			return slim_false;
		}
		top = TJSRegArray_LockTop(in_reg);
	}
	if (in_code->uBase.fType == JS_OPRTR_PREINCREMENT || in_code->uBase.fType == JS_OPRTR_POSTINCREMENT) {
		TJSValue_SetInt(&v,  1);
	} else {
		TJSValue_SetInt(&v, -1);
	}
	TJSValue_additionNumber(&top[-1], &v, TJSThread_Context(self), &after);
	SLIM_ASSERT(TJSValue_IsNumber(&top[-1]) && TJSValue_IsNumber(&after));

	if (!TJSCode_IsPostOperator(in_code->uBase.fType)) {
		/* return value for ++x, --x */
		TJSValue_ShallowCopy(&top[-1], &after);
		iself->fFrame.fInstructionState = JS_INST_STATE_UNARYASSIGN_PUT1;
	}

	if (iself->fFrame.fInstructionState != JS_INST_STATE_UNARYASSIGN_PUT2) {
put1:
		if (!TJSThread_InvokePut(self, obj, id, &after)) {
			TJSRegArray_UnlockTop(in_reg);
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTSETTER)
				iself->fFrame.fInstructionState = JS_INST_STATE_UNARYASSIGN_PUT2;
			return slim_false;
		}
	} else {
put2:
		TJSThread_TidyInternalReturnValue(self, iself);
	}
	JSDebug_NotifyAssign(self, iself, in_code, obj, id, &top[-1]);

#if 0
	/* delete stk[-3] */
	TJSValue_Delete(&top[-3]);
#endif
	/* stk[-3] = stk[-1] */
	TJSValue_Move(&top[-3], &top[-1]);
	/* delete stk[-2] */
	TJSValue_Delete(&top[-2]);
	TJSRegArray_UnlockTop(in_reg);
	TJSRegArray_RemoveLastN(in_reg, 2);
	return slim_true;
}

static slim_bool
TJSThread_BranchUnaryOperator(TJSThread self, TJSRegArray *in_reg, TJSCode *in_code)
{
	TJSValue *vp1, dst;

	vp1 = TJSRegArray_LockLast(in_reg);
	switch(in_code->uBase.fType) {
	case JS_OPRTR_UNARYPLUS:
	case JS_OPRTR_UNARYMINUS:
	case JS_OPRTR_BITWISENOT:
		if (TJSValue_IsObj(vp1)) {
			TJSRegArray_UnlockLast(in_reg);
			return TJSRegArray_ToPrimitive(self, in_reg, TJSRegArray_Length(in_reg) - 1, JS_HINT_NUMBER);
		}
		break;
	case JS_OPRTR_LOGICALNOT:
	case JS_RSRV_VOID:
		break;
	}

	SLIM_ASSERT(TJSValue_IsOperand(vp1));
	/* stk[-1] = @ stk[-1] */
	if (!TJSValue_ApplyUnaryOperator(in_code->uBase.fType, vp1, TJSThread_Context(self), &dst)) {
		TJSRegArray_UnlockLast(in_reg);
		TJSThread_SetMemoryError(self);
		return slim_false;
	}
	TJSValue_Delete(vp1);
	TJSValue_ShallowCopy(vp1, &dst);
	TJSRegArray_UnlockLast(in_reg);
	return slim_true;
}

static void
TJSThread_BranchLID(TJSThread self, iTJSThread *iself, TJSCode *in_code)
{
	TJSClass *classe = iself->fClass;
	TFixedString prop, prop2;
	TJSObject base;
	TJSValue result;
	TJSUnaryAssignInfo info;
	TJSCode *jscode;
	slim_int err;
	TJSValue value[3], *vp;
	TJSDirectAccessor accessor;

	prop = in_code->uID.fID;
	base = TJSThread_SearchBaseObject_V(self, iself->fFrame.fScope, &in_code->uID, &classe->fObjVisit, &accessor);
	if (TJSThread_CheckBreakProgress(self))
		return;
	if (base && (in_code->uID.fIDFlag & SLIM_JSCODE_FLAG_UO)) {
		jscode = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC + 1, &iself->fCurrentThreadBuffer.fCodeVisit);
		SLIM_ASSERT((jscode->uBase.fType == JS_OPRTR_PREINCREMENT) || (jscode->uBase.fType == JS_OPRTR_PREDECREMENT) ||
			(jscode->uBase.fType == JS_OPRTR_POSTINCREMENT) || (jscode->uBase.fType == JS_OPRTR_POSTDECREMENT));
		SLIM_ASSERT(jscode->uFlag.fFlag & SLIM_JSCODE_FLAG_REFERENCE);
		info.fCode = jscode;
		info.fContext = iself->fContext;
		if (accessor != slim_nil) {
			SLIM_ASSERT(in_code->uID.fIDFlag & SLIM_JSCODE_FLAG_LOCALVAR);
			SLIM_ASSERT(TJSBindHash_IndexOfProperty((TJSBindHash)accessor, in_code->uID.fID) == in_code->uID.fLocalIndex);
			vp = TJSDirectAccessor_LocateItem(accessor, in_code->uID.fLocalIndex);
			if (!(TJSValue_IsDelayObj(vp))) {
				err = JSThread_ApplyUnaryAssignOperator(vp, JS_A_DONTDELETE /* Ugh!: */, (slim_opaque)&info, &result);
				if (err == SLIM_E_OK) {
					TJSDirectAccessor_UnlocateItem(accessor, in_code->uID.fLocalIndex);
					goto supported;
				}
			}
			TJSDirectAccessor_UnlocateItem(accessor, in_code->uID.fLocalIndex);
		}
		err = TJSObject_InvokeApplyOperator(self, base, prop, JSThread_ApplyUnaryAssignOperator, (slim_opaque)&info, &result);
		if (err == SLIM_E_OK) {
supported:
			JSDebug_NotifyAssign(self, iself, jscode, base, prop, &result);
			if (!(jscode->uFlag.fFlag & SLIM_JSCODE_FLAG_J)) {
				if (TJSRegArray_Append(&iself->fFrame.fReg, &result) < 0) {
					TJSValue_Delete(&result);
					TJSThread_SetMemoryError(self);
					return;
				}
				iself->fFrame.fReg.fDVCookie = 0;
				iself->fFrame.fPC += 2;
				return;
			} else {
				TJSValue_Delete(&result);
				iself->fFrame.fReg.fDVCookie = 0;
				jscode = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC + 2, &iself->fCurrentThreadBuffer.fCodeVisit);
				SLIM_ASSERT(jscode->uBase.fType == JS_INST_J);
				TJSThread_BranchJmp(self, iself, jscode->uAddr.fAddr, jscode->uAddr.fDepth);
				TJSRegArray_MakeEmpty(&iself->fFrame.fReg);
				return;
			}
		}
	}
	if (base) {
		TJSValue_SetObj(&value[0], iself->fClass, base);
	} else {
		TJSValue_SetNull(&value[0]);
	}
	prop2 = FixedString_NewFS(prop);
	TJSValue_SetLID(&value[1], prop2);
	TJSValue_SetUndefined(&value[2]);
	if (TJSRegArray_AppendN(&iself->fFrame.fReg, &value[0], 3) < 0) {
		TFixedString_Delete(prop2);
		TJSThread_SetMemoryError(self);
		return;
	}
	iself->fFrame.fPC++;
}

static void
TJSThread_BranchCall(TJSThread self, iTJSThread *iself, TJSCode *in_code)
{
	TJSClass *classe = iself->fClass;
	TJSObjectClass *obj_classe;
	TJSObject base, obj;
	TFixedString prop;
	TJSValue v;

	SLIM_ASSERT(in_code->uIntpair.fInt1 >= 0);
	if (in_code->uIntpair.fInt3 & SLIM_JSCODE_FLAG_REFERENCE) {
		/* [base] [prop] [] [arg0] ... [arg(n-1)] */
		iself->fFrame.fReg.fRefSize = 3;
		iself->fFrame.fReg.fArgc = in_code->uIntpair.fInt1;
		iself->fFrame.fReg.fRet = TJSRegArray_Length(&iself->fFrame.fReg)
			- iself->fFrame.fReg.fArgc - iself->fFrame.fReg.fRefSize;
		SLIM_ASSERT(iself->fFrame.fReg.fRet >= 0);
		if (!TJSRegArray_GetItemRef(&iself->fFrame.fReg, iself->fFrame.fReg.fRet, &base, &prop)) {
			TJSRegArray_GetItem(&iself->fFrame.fReg, TJSRegArray_Length(&iself->fFrame.fReg) - 1, &v);
			if (in_code->uBase.fType == JS_INST_CALL)
				TJSThread_SetTypeError_Function(self, slim_nil, &v);
			else
				TJSThread_SetTypeError_Constructor(self, slim_nil, &v);
			return;
		}
		if (iself->fFrame.fInstructionState != JS_INST_STATE_CALL) {
			if (!TJSThread_InvokeGetValue_V(self, base, prop, &v, &classe->fObjVisit)) {
				if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER)
					iself->fFrame.fInstructionState = JS_INST_STATE_CALL;
				return;
			}
		} else {
			TJSThread_MoveInternalReturnValue(self, iself, &v);
		}
		TJSRegArray_SetItem(&iself->fFrame.fReg, TJSRegArray_Length(&iself->fFrame.fReg) - iself->fFrame.fReg.fArgc - 1, &v);
	} else {
		/* [obj] [arg0] ... [arg(n-1)] */
		iself->fFrame.fReg.fRefSize = 1;
		iself->fFrame.fReg.fArgc = in_code->uIntpair.fInt1;
		iself->fFrame.fReg.fRet = TJSRegArray_Length(&iself->fFrame.fReg)
			- iself->fFrame.fReg.fArgc - iself->fFrame.fReg.fRefSize;
		SLIM_ASSERT(iself->fFrame.fReg.fRet >= 0);
		TJSRegArray_GetItem(&iself->fFrame.fReg, iself->fFrame.fReg.fRet, &v);
		base = slim_nil;
		prop = slim_nil;
	}
	iself->fFrame.fPC++;
	iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
	obj = js_obj_nil;
	if (TJSValue_IsObj(&v)) {
		obj = TJSValue_Obj(&v);
		obj_classe = TJSObject_VisitNAt(&classe->fObjList, obj, &classe->fObjVisit)->fClass;
		if (!obj_classe || !obj_classe->fCall || !obj_classe->fConstruct)
			obj = js_obj_nil;
	}
	if (obj) {
		/*	If base object(this object) is an activation object,
		  use a global object. see ECMA3 11.2.3, 10.2.3 */
		if (!base || JSLocalConstructor_Instanceof(classe, base))
			base = TJSScope_LastObj(iself->fFrame.fScope);
		TJSThread_EndVisitCode(self);
		JSDebug_SetCallFuncName(classe, prop);
		if (in_code->uBase.fType == JS_INST_CALL)
			TJSFunctionObject_InvokeCall_V(self, base, obj, &iself->fFrame.fReg, &classe->fObjVisit);
		else
			TJSFunctionObject_InvokeConstruct_V(self, base, obj, &iself->fFrame.fReg, &classe->fObjVisit);
		JSDebug_SetCallFuncName(classe, slim_nil);
		TJSThread_BeginVisitCode(self);
		return;
	} else {
		if (in_code->uBase.fType == JS_INST_CALL)
			TJSThread_SetTypeError_Function(self, prop, &v);
		else
			TJSThread_SetTypeError_Constructor(self, prop, &v);
	}
}

static void
TJSThread_BranchCCode(TJSThread self, iTJSThread *iself, slim_int in_limit_time)
{
	SLIM_ASSERT(iself->fFrame.fFObj && !iself->fFrame.fTJSFunction);
	if (!(iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_DONE_PRECHECK)) {
		TJSValue v;
		TJSObject_Value(TJSThread_JSClass(self), iself->fFrame.fFObj, &v);
		if (v.uCCode.fCCodeInfo->fPreCheckProc) {
			(*v.uCCode.fCCodeInfo->fPreCheckProc)(self, iself->fFrame.fThis, iself->fFrame.fFObj,
				&iself->fFrame.fReg, v.uCCode.fPreCheckData);
		}
		iself->fFrame.fFrameFlag |= SLIM_JSFRAME_FLAG_DONE_PRECHECK;
	}
	while(iself->fFrame.fFObj && iself->fFrame.fCCode && !(iself->fThreadFlag & (JSTHREAD_FLAG_BREAKPROGRESS|JSTHREAD_FLAG_CHECKCOUNT))) {
		SLIM_ASSERT(iself->fFrame.fFObj && !iself->fFrame.fTJSFunction);
		(*(iself->fFrame.fCCode))(self, iself->fFrame.fThis, iself->fFrame.fFObj,
			&iself->fFrame.fReg);
		if ((iself->fThreadFlag & JSTHREAD_FLAG_ENABLE_LOOPCOUNT) && (++iself->fFrame.fCount > JS_LOOP_COUNT))
			iself->fThreadFlag |= JSTHREAD_FLAG_CHECKCOUNT;
		/* for [[call]] was called */
		if (!(iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_DONE_PRECHECK))
			break;
		if (slimGetTickCount() - in_limit_time > 0 || slimIsYielding())
			break;
	}
}

slim_int
TJSThread_Progress(TJSThread self, slim_int in_max_staytime)
{
	iTJSThread *iself;
	TJSCode *jscode;
	TJSValue v;
	TFixedString prop;
	slim_int idflag;
	slim_bool b, update_tick;
	TJSClass *classe;
	slim_int limittime, loop, err, start_tick, tick, tick_count;
	TJSObject object_prototype;
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_int off, len;
#endif

	if (!TJSThread_IsProgress(self)) {
		return SLIM_E_OK;
	}

	iself = TJSThread_Lock(self);
	classe = iself->fClass;
	TJSThread_BeginVisitCode(self);
	object_prototype = TJSContext_Prototype(iself->fContext, JS_CONTEXT_OBJECT_PROTOTYPE);
	SLIM_VERIFY(TJSObject_BeginVisitN(&classe->fObjList, object_prototype, &classe->fObjVisit));

	start_tick = slimGetTickCount();
	limittime = start_tick + in_max_staytime;
	iself->fProgressLimitTime = limittime;

	if (iself->fThreadFlag & JSTHREAD_FLAG_TIMEOUT_POSTED) {
		/* still waiting for browser command that asks for user's action */
		err = SLIM_E_IOSLEEP;
		goto exit;
	} else if (!(iself->fThreadFlag & JSTHREAD_FLAG_IGNORE_TIMEOUT)) {
		/* check execution timeout of script */
		if (iself->fExecutionTimeout < iself->fElapsedTime) {
			SLIM_ASSERT(classe->fPostTimeoutDialogProc != slim_nil);
			if ((*classe->fPostTimeoutDialogProc)((slim_opaque)self)) {
				iself->fThreadFlag |= JSTHREAD_FLAG_TIMEOUT_POSTED;
				err = SLIM_E_IOSLEEP;
			} else {
				TJSThread_SetMemoryError(self);
				err = SLIM_E_NOMEM;
			}
			goto exit;
		}
	}

	tick = start_tick;
	tick_count = 0;
	update_tick = slim_false;

	for(loop = 0;; loop++) {
		if (!iTJSThread_IsProgress(iself)) {
			err = SLIM_E_OK;
			goto exit;
		}
		if (iself->fThreadFlag & (JSTHREAD_FLAG_BREAKPROGRESS|JSTHREAD_FLAG_CHECKCOUNT)) {
			if (iself->fThreadFlag & (JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP)) {
				if (iself->fThreadFlag & JSTHREAD_FLAG_WOULDBLOCK)
					err = SLIM_E_WOULDBLOCK;
				else
					err = SLIM_E_IOSLEEP;
				iself->fThreadFlag &= ~(JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP);
				break;
			}
			if (iTJSThread_CheckError(iself)) {
#ifdef SLIM_CONFIG_JS_DEBUG
				if (!JSDebug_ThreadNotifyBreakPoint(self, iself))
					continue;
#endif
				if (!TJSThread_ThrowError(self)) {
					err = SLIM_E_NOMEM;
					goto exit;
				}
				SLIM_ASSERT(SLIM_IF_THEN(iTJSThread_IsProgress(iself), !iTJSThread_CheckError(iself)));
				continue;
			}
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER) {
				TJSThread_InvokeGetter(self, iself);
				SLIM_ASSERT(!(iself->fThreadFlag & JSTHREAD_FLAG_REQUESTGETTER));
				continue;
			}
			if (iself->fThreadFlag & JSTHREAD_FLAG_REQUESTSETTER) {
				TJSThread_InvokeSetter(self, iself);
				SLIM_ASSERT(!(iself->fThreadFlag & JSTHREAD_FLAG_REQUESTSETTER));
				continue;
			}
			err = TJSThread_CheckCount(self, iself);
			if (err != SLIM_E_OK) {
				goto exit;
			}
		}
		SLIM_ASSERT(!(iself->fThreadFlag & (JSTHREAD_FLAG_BREAKPROGRESS|JSTHREAD_FLAG_CHECKCOUNT)));

		tick_count++;
		if ((tick_count == JSTHREAD_TICK_COUNT) || update_tick) {
			tick = slimGetTickCount();
			tick_count = 0;
			update_tick = slim_false;
		}

		if (loop > 0 && (tick - limittime > 0 || slimIsYielding())) {
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		if (iself->fFrame.fCCode) {
			TJSThread_BranchCCode(self, iself, limittime);
			update_tick = slim_true;
			continue;
		}
		jscode = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC, &iself->fCurrentThreadBuffer.fCodeVisit);
#ifdef SLIM_CONFIG_JS_DEBUG
		TJSCode_DebugOfflen(jscode, &off, &len);
		if (len > 0) {
			iself->fFrame.fCurrentOfflen.off = off;
			iself->fFrame.fCurrentOfflen.len = len;
		}
		if (jscode->uDebugInfo.fFlag & SLIM_JSCODE_DEBUG_FLAG_BREAKPOINT) {
			if (!JSDebug_ThreadNotifyBreakPoint(self, iself))
				continue;
		}
#endif
		TJSThread_Display(classe, self);
		JSDebug_NotifyExecute(self, iself, jscode);
		switch(jscode->uBase.fType) {
		case JS_PRM_ID:
			TJSThread_BranchID(self, iself, jscode);
			continue;

		case JS_PRM_STRING:
		case JS_PRM_NAN:
		case JS_PRM_POSITIVEINFINITY:
		case JS_PRM_NEGATIVEINFINITY:
		case JS_PRM_DOUBLE:
		case JS_PRM_INT:
		case JS_PRM_MINUSZERO:
		case JS_PRM_UNDEFINED:
		case JS_PRM_NULL:
		case JS_PRM_BOOL:
		case JS_PRM_OBJECT:
			TJSRegArray_Put(self, &iself->fFrame.fReg, TJSCode_Value(jscode));
			iself->fFrame.fPC++;
			continue;

		case JS_OPRTR_ASSIGN:
			if (!(jscode->uFlag.fFlag & SLIM_JSCODE_FLAG_REFERENCE)) {
				TJSThread_SetSyntaxError_InvalidAssign(self);
				continue;
			}
			if (!TJSThread_BranchBinarySimpleAssignOperator(self, iself, &iself->fFrame.fReg))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
			continue;

		case JS_RSRV_DELETE:
			TJSThread_BranchDelete(self, &iself->fFrame.fReg, jscode->uFlag.fFlag);
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_RSRV_TYPEOF:
			if (!TJSThread_BranchTypeof(self, iself, &iself->fFrame.fReg, jscode->uFlag.fFlag))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_OPRTR_PREINCREMENT:
		case JS_OPRTR_PREDECREMENT:
		case JS_OPRTR_POSTINCREMENT:
		case JS_OPRTR_POSTDECREMENT:
			if (!(jscode->uFlag.fFlag & SLIM_JSCODE_FLAG_REFERENCE)) {
				TJSThread_SetSyntaxError_InvalidAssign(self);
				continue;
			}
			if (!TJSThread_BranchUnaryAssignOperator(self, iself, &iself->fFrame.fReg, jscode))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
			continue;

		case JS_OPRTR_UNARYPLUS:
		case JS_OPRTR_UNARYMINUS:
		case JS_OPRTR_BITWISENOT:
		case JS_OPRTR_LOGICALNOT:
		case JS_RSRV_VOID:
			if (!TJSThread_BranchUnaryOperator(self, &iself->fFrame.fReg, jscode))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_OPRTR_ADDITIONASSIGN:
		case JS_OPRTR_SUBTRACTIONASSIGN:
		case JS_OPRTR_MULTIPLICATIONASSIGN:
		case JS_OPRTR_DIVISIONASSIGN:
		case JS_OPRTR_REMAINDERASSIGN:
		case JS_OPRTR_LEFTSHIFTASSIGN:
		case JS_OPRTR_RIGHTSHIFTASSIGN:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFTASSIGN:
		case JS_OPRTR_BITWISEXORASSIGN:
		case JS_OPRTR_BITWISEORASSIGN:
		case JS_OPRTR_BITWISEANDASSIGN:
			if (!(jscode->uFlag.fFlag & SLIM_JSCODE_FLAG_REFERENCE)) {
				TJSThread_SetSyntaxError_InvalidAssign(self);
				continue;
			}
			if (!TJSThread_BranchBinaryCompoundAssignOperator(self, iself, &iself->fFrame.fReg, jscode))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
			continue;

		case JS_OPRTR_COMMA:
		case JS_OPRTR_STRICTINEQUAL:
		case JS_OPRTR_STRICTEQUAL:
		case JS_OPRTR_INEQUAL:
		case JS_OPRTR_EQUAL:
		case JS_OPRTR_ADDITION:
		case JS_OPRTR_SUBTRACTION:
		case JS_OPRTR_MULTIPLICATION:
		case JS_OPRTR_DIVISION:
		case JS_OPRTR_REMAINDER:
		case JS_OPRTR_LEFTSHIFT:
		case JS_OPRTR_RIGHTSHIFT:
		case JS_OPRTR_UNSIGNEDRIGHTSHIFT:
		case JS_OPRTR_LESS:
		case JS_OPRTR_LESSEQUAL:
		case JS_OPRTR_GREATER:
		case JS_OPRTR_GREATEREQUAL:
		case JS_OPRTR_BITWISEXOR:
		case JS_OPRTR_BITWISEOR:
		case JS_OPRTR_BITWISEAND:
			if (!TJSThread_BranchBinaryOperator(self, iself, &iself->fFrame.fReg, jscode))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_RSRV_IN:
			if (!TJSThread_BranchInOperator(self, iself, &iself->fFrame.fReg))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_RSRV_INSTANCEOF:
			if (!TJSThread_BranchInstanceofOperator(self, iself, &iself->fFrame.fReg))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_OPRTR_DOT:
			if (!TJSThread_BranchDotOperator(self, iself, &iself->fFrame.fReg))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		case JS_OPRTR_DOTREF:
			if (!TJSThread_BranchDotRefOperator(self, iself, &iself->fFrame.fReg))
				continue;
			iself->fFrame.fReg.fDVCookie = 0;
			iself->fFrame.fPC++;
			continue;

		default:
			SLIM_ASSERT(slim_false);
			SLIM_JS_DP(classe, ("bad instruction %d", jscode->uBase.fType));
			TJSThread_SetFatalError(self);
			continue;

		case JS_PRM_DID:
			prop = jscode->uID.fID;
			idflag = jscode->uID.fIDFlag;
			jscode = TJSFunction_VisitAt(iself->fFrame.fTJSFunction, iself->fFrame.fPC + 1, &iself->fCurrentThreadBuffer.fCodeVisit);
			switch(jscode->uBase.fType) {
			case JS_OPRTR_DOT:
				/* (object) . prop */
				if (!TJSThread_BranchBinaryOperatorDot1(self, iself, prop))
					continue;
				iself->fFrame.fPC += 2;
				continue;
			default:
				/* (object) . prop (=) */
				TJSValue_SetLID(&v, prop);
				v.uID.fIDFlag = idflag;
				if (TJSRegArray_Put(self, &iself->fFrame.fReg, &v) < 0)
					continue;
				iself->fFrame.fPC++;
				continue;
			}

		case JS_PRM_LID:
			TJSThread_BranchLID(self, iself, jscode);
			continue;

		case JS_RSRV_THIS:
			SLIM_ASSERT(iself->fFrame.fThis != js_obj_nil);
			TJSValue_SetObj(&v, iself->fClass, iself->fFrame.fThis);
			TJSRegArray_Put(self, &iself->fFrame.fReg, &v);
			iself->fFrame.fPC++;
			continue;
		case JS_RSRV_FUNCTION:
			TJSThread_BranchFunction(self, iself, jscode->uFunction.fFunction, iself->fFrame.fContextObject);
			iself->fFrame.fPC++;
			continue;
		case JS_INST_DOTASSIGN2:
			if (!TJSThread_BranchDotassign2(self, &iself->fFrame.fReg))
				continue;
			iself->fFrame.fPC++;
			continue;

		case JS_INST_JT:
		case JS_INST_JF:
			b = TJSRegArray_TidyLastToBoolean(&iself->fFrame.fReg);
			if (jscode->uBase.fType == JS_INST_JT && !b ||
				jscode->uBase.fType == JS_INST_JF && b) {
				iself->fFrame.fPC++;
				continue;
			}
		case JS_INST_J:	/* label_id and depth */
			TJSThread_BranchJmp(self, iself, jscode->uAddr.fAddr, jscode->uAddr.fDepth);
			TJSRegArray_MakeEmpty(&iself->fFrame.fReg);
			continue;

		case JS_OPRTR_LOGICALOR:
		case JS_OPRTR_LOGICALAND:
			TJSRegArray_GetItem(&iself->fFrame.fReg, TJSRegArray_Length(&iself->fFrame.fReg) - 1, &v);
			b = TJSValue_ToBoolean(&v);
			if (jscode->uBase.fType == JS_OPRTR_LOGICALOR && !b ||
				jscode->uBase.fType == JS_OPRTR_LOGICALAND && b) {
				TJSValue_Delete(&v);
				TJSRegArray_RemoveLast(&iself->fFrame.fReg);
				iself->fFrame.fPC++;
				continue;
			} else {
				TJSThread_BranchJmp(self, iself, jscode->uAddr.fAddr, 0);
				continue;
			}

		case JS_OPRTR_CONDITIONAL:
			b = TJSRegArray_TidyLastToBoolean(&iself->fFrame.fReg);
			if (b) {
				iself->fFrame.fPC++;
				continue;
			} else {
				TJSThread_BranchJmp(self, iself, jscode->uAddr.fAddr, 0);
				continue;
			}

		case JS_OPRTR_COLON:	/* ?: operator. label_id and depth */
			TJSThread_BranchJmp(self, iself, jscode->uAddr.fAddr, 0);
			continue;

		case JS_RSRV_CASE:
			TJSThread_BranchCase(self, iself, jscode->uAddr.fAddr);
			continue;

		case JS_INST_CALL:
		case JS_RSRV_NEW:
			TJSThread_BranchCall(self, iself, jscode);
			continue;

		case JS_INST_FORIN:
			TJSThread_BranchForin(self, iself);
			continue;

		case JS_INST_GETPROP:
			TJSThread_BranchEnumerate(self, iself, jscode);
			continue;

		case JS_RSRV_WITH:
			TJSThread_BranchWith(self, iself);
			break;

		case JS_INST_POPWITH:
			TJSThread_CompletionReg(self, iself, JS_C_POPWITH);
			break;

		case JS_RSRV_TRY:
			TJSThread_BranchTry(self, iself, jscode->uAddrpair.fAddr1, jscode->uAddrpair.fAddr2);
			break;

		case JS_RSRV_CATCH:
			TJSThread_BranchCatch(self, iself, jscode);
			break;

		case JS_RSRV_FINALLY:
			TJSThread_BranchFinally(self, iself);
			break;

		case JS_INST_POPFINALLY:
			TJSThread_BranchFinally(self, iself);
			TJSThread_CompletionReg(self, iself, JS_C_POPFINALLY);
			continue;
		case JS_RSRV_THROW:
			TJSThread_CompletionReg(self, iself, JS_C_THROW);
			continue;
		case JS_RSRV_RETURN:
			TJSThread_CompletionReg(self, iself, JS_C_RETURN);
			continue;
		case JS_INST_END:
			TJSThread_CompletionNormal(self, iself, JS_C_NORMAL);
			continue;
		case JS_RSRV_FOR:
		case JS_RSRV_VAR:
			/* for debug infomation */
			iself->fFrame.fPC++;
			continue;
		}/* ******** switch end ******** */
		iself->fFrame.fPC++;
	}	/* ******** loop end ******** */

	SLIM_ASSERT(iself->fCType == JS_C_NORMAL || iself->fCType == JS_C_THROW ||
		iself->fCType == JS_C_RETURN || (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING));
exit:
	TJSObject_EndVisitN(&classe->fObjList, &classe->fObjVisit);
	TJSThread_EndVisitCode(self);
	iself->fElapsedTime += slimGetTickCount() - start_tick;
	TJSThread_Unlock(self);
	return err;
}

slim_bool
TJSThread_PushFrame(TJSThread self, TJSFrame *in_state)
{
	slim_int i;
	iTJSThread *iself;

	iself = TJSThread_Lock(self);
	if (TJSFrameArray_Length(&iself->fStack) > JS_CONFIG_MAX_STACK_FRAME)
		goto exit;
	i = TJSFrameArray_Append(&iself->fStack, &iself->fFrame);
	if (i < 0)
		goto exit;

	TJSRegArray_Move(&TJSFrameArray_LocateItem(&iself->fStack, i)->fReg, &iself->fFrame.fReg);
	TJSFrameArray_UnlocateItem(&iself->fStack, i);
	TJSFrame_Move(&iself->fFrame, in_state);
	JSDebug_NotifyCall(self, iself);
	TJSThread_Unlock(self);
	return slim_true;
exit:
	TJSThread_Unlock(self);
	TJSThread_SetMemoryError(self);
	return slim_false;
}

static void
iTJSThread_PopFrame(iTJSThread *iself, slim_int *inout_len)
{
	if (*inout_len > 0) {
		TJSFrame_Move(&iself->fFrame, TJSFrameArray_LocateItem(&iself->fStack, *inout_len - 1));
		TJSFrameArray_UnlocateItem(&iself->fStack, *inout_len - 1);
		TJSFrameArray_RemoveLast(&iself->fStack);
	}
	--*inout_len;
}

static void
iTJSThread_PopFrameNoCall(iTJSThread *iself, slim_int *inout_len)
{
	slim_int pc, count, state;
	TJSRegArray reg;
#ifdef SLIM_CONFIG_JS_DEBUG
	slim_offlen offlen;
#endif

	if (*inout_len > 0) {
		pc = iself->fFrame.fPC;
		state = iself->fFrame.fInstructionState;
		count = iself->fFrame.fCount;
		reg = iself->fFrame.fReg;
#ifdef SLIM_CONFIG_JS_DEBUG
		offlen = iself->fFrame.fCurrentOfflen;
#endif
		/* Don't move JSRegArray */
		TJSFrameArray_GetItem(&iself->fStack, *inout_len - 1, &iself->fFrame);
		TJSFrameArray_RemoveLast(&iself->fStack);

		iself->fFrame.fPC = pc;
		iself->fFrame.fInstructionState = state;
		iself->fFrame.fCount = count;
		iself->fFrame.fReg = reg;
#ifdef SLIM_CONFIG_JS_DEBUG
		iself->fFrame.fCurrentOfflen = offlen;
#endif
	}
	--*inout_len;
}

/*
	return or throw the last element of TJSRegArray. 
	break, continue

  NOTE:
	Before and after calling this function, TJSThread_BeginVisitCode(self) and 
	TJSThread_EndVisitCode(self) must be called. 
  */

static void
TJSThread_CompletionReg(TJSThread self, iTJSThread *iself, js_ctype in_ctype)
{
	slim_int i;

	SLIM_ASSERT(in_ctype != JS_C_NORMAL);

	TJSValue_SetUndefined(&iself->fCValue);
	if (in_ctype == JS_C_RETURN || in_ctype == JS_C_THROW) {
		i = TJSRegArray_Length(&iself->fFrame.fReg) - 1;
		if (i >= 0) {
			iTJSThread_SetCValue(iself, TJSRegArray_LocateItemX(&iself->fFrame.fReg, i));
			TJSRegArray_UnlocateItemX(&iself->fFrame.fReg, i);
			TJSRegArray_RemoveLast(&iself->fFrame.fReg);
		}
	}
	TJSThread_Completion(self, iself, in_ctype);
}

static void
TJSThread_CompletionNormal(TJSThread self, iTJSThread *iself, js_ctype in_ctype)
{
	slim_int i;
	slim_int funcflag;

	SLIM_ASSERT(in_ctype == JS_C_NORMAL);

	TJSValue_SetUndefined(&iself->fCValue);
	funcflag = TJSFunctionObject_FuncFlag(iself->fClass, iself->fFrame.fFObj);
	if (funcflag & JS_FUNCTION_FLAG_USE_LAST_VALUE) {
		i = TJSRegArray_Length(&iself->fFrame.fReg) - 1;
		if (i >= 0) {
			iTJSThread_SetCValue(iself, TJSRegArray_LocateItemX(&iself->fFrame.fReg, i));
			TJSRegArray_UnlocateItemX(&iself->fFrame.fReg, i);
			TJSRegArray_RemoveLast(&iself->fFrame.fReg);
		}
	}
	TJSThread_Completion(self, iself, in_ctype);
}

/*
	return or throw iself->fCValue. 
	iself->fCValue (, iself->fCTarget, and iself->fCDepth) must be initalized. 
*/

static void
TJSThread_Completion(TJSThread self, iTJSThread *iself, js_ctype in_ctype)
{
	slim_int stklen, funcflag;
	TJSValue v;

	stklen = TJSFrameArray_Length(&iself->fStack);

	while(stklen > 0) {
		if (in_ctype == JS_C_BREAK && iself->fCDepth <= 0) {
			SLIM_ASSERT(iself->fCDepth == 0);
			iTJSThread_JmpLabel(iself, iself->fCTarget);
			goto exit_while;
		}
		switch(iself->fFrame.fFCType) {
		case JS_F_CONSTRUCT:
			/* If a construct doesn't return any object value, return this object. */
			if ((in_ctype == JS_C_NORMAL || in_ctype == JS_C_RETURN) &&
				!TJSValue_IsObj(iTJSThread_CValue(iself))) {
				TJSThread_DeleteCValue(self);
				TJSValue_SetObj(&v, iself->fClass, iself->fFrame.fThis);
				iTJSThread_SetCValue(iself, &v);
			}

		case JS_F_CALL:
			if (in_ctype == JS_C_RETURN) {
				funcflag = TJSFunctionObject_FuncFlag(iself->fClass, iself->fFrame.fFObj);
				if (funcflag & JS_FUNCTION_FLAG_INHIBIT_RETURN)
					goto exit_error;
			}

			JSDebug_NotifyReturn(self, iself, in_ctype, (TFixedString)iself->fFrame.fDebugData);

			TJSFrame_FinalizeCall(iself->fClass, self, &iself->fFrame);

			TJSThread_EndVisitCode(self);
			iTJSThread_PopFrame(iself, &stklen);
			TJSThread_BeginVisitCode(self);

			SLIM_ASSERT(stklen >= 0);
			TJSRegArray_TidyArg(&iself->fFrame.fReg);

			switch(in_ctype) {
			case JS_C_NORMAL:
			case JS_C_RETURN:
				if (stklen > 0) {
					if (iself->fFrame.fReg.fRet >= 0) {
						TJSRegArray_SetResult(self, &iself->fFrame.fReg,
							iTJSThread_CValue(iself));
						if (TJSValue_IsObj(iTJSThread_CValue(iself)))
							TJSObject_GCUnlock(iself->fClass, TJSValue_Obj(iTJSThread_CValue(iself)));
					} else {
						if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_REQUESTINTERNALRETURN) {
							iself->fFrame.fFrameFlag &= ~SLIM_JSFRAME_FLAG_REQUESTINTERNALRETURN;
							SLIM_ASSERT(!(iself->fThreadFlag & JSTHREAD_FLAG_INTERNALRETURN));
							TJSValue_Move(&iself->fInternalParameter.uReturn.fReturnValue, iTJSThread_CValue(iself));
							iself->fThreadFlag |= JSTHREAD_FLAG_INTERNALRETURN;
						} else {
							SLIM_ASSERT(slim_false);
						}
					}
				}
				goto exit_while;
			case JS_C_THROW:
			case JS_C_MAKEEMPTY:
				continue;
			}
			goto exit_error; /* JS_C_BREAK */

		case JS_F_FORIN:
			if (iself->fFrame.fFC.uForin.fEnumObj)
				TJSObject_GCUnlock(iself->fClass, iself->fFrame.fFC.uForin.fEnumObj);
			TJSObject_GCUnlock(iself->fClass, iself->fFrame.fFC.uForin.fBaseObj);
			TFixedString_Delete(iself->fFrame.fFC.uForin.fEnumID);

			iTJSThread_PopFrameNoCall(iself, &stklen);

			switch(in_ctype) {
			case JS_C_BREAK:
				iself->fCDepth--;
			case JS_C_RETURN:
			case JS_C_THROW:
			case JS_C_MAKEEMPTY:
				continue;
			}
			goto exit_error;

		case JS_F_WITH:
			TJSObject_GCUnlock(iself->fClass, TJSScope_Head(iself->fFrame.fScope));
			TJSScope_Delete(iself->fFrame.fScope);

			iTJSThread_PopFrameNoCall(iself, &stklen);

			if (in_ctype == JS_C_POPWITH) {
				goto exit_while;
			} else if (in_ctype == JS_C_BREAK) {
				iself->fCDepth--;
				continue;
			} else if (in_ctype == JS_C_RETURN || in_ctype == JS_C_THROW ||
				in_ctype == JS_C_MAKEEMPTY) {
				continue;
			}
			goto exit_error;

		case JS_F_TRY:
			if (in_ctype == JS_C_THROW) {
				if (iTJSThread_JmpLabel(iself, iself->fFrame.fFC.uTry.fCatch) != -1) {
					/* jmp catch */
					iself->fFrame.fFC.uTry.fCType = JS_C_NORMAL;
					iself->fCType = JS_C_THROW;
					goto exit_while2;
				}
				/* Catch statement doesn't exist. */
			}
		case JS_F_CATCH:
			if (in_ctype == JS_C_POPWITH || in_ctype == JS_C_NORMAL ||
				in_ctype == JS_C_POPFINALLY) {
				goto exit_error;
			} else if (in_ctype == JS_C_MAKEEMPTY) {
				TJSThread_BranchFinally(self, iself);
				continue;
			}
			/* store a result of try or catch statement */
			iself->fFrame.fFC.uTry.fCType = in_ctype;
			if (in_ctype == JS_C_THROW || in_ctype == JS_C_RETURN) {
				iself->fFrame.fFC.uTry.fCValue = iself->fCValue;/* JS_C_THROW, JS_C_RETURN */
			} else if (in_ctype == JS_C_BREAK) {
				iself->fFrame.fFC.uTry.fCTarget = iself->fCTarget;/* JS_C_BREAK */
				iself->fFrame.fFC.uTry.fCDepth = iself->fCDepth;/* JS_C_BREAK */
			}
			/* jmp finally */
			iTJSThread_JmpLabel(iself, iself->fFrame.fFC.uTry.fFinally);
			iself->fCType = JS_C_NORMAL;
			goto exit_while;

		case JS_F_FINALLY:
			if (in_ctype == JS_C_POPWITH || in_ctype == JS_C_NORMAL) {
				goto exit_error;
			} else if (in_ctype == JS_C_POPFINALLY) {
				/* Restore a result of try or catch */
				in_ctype = iself->fFrame.fFC.uTry.fCType;
				if (in_ctype == JS_C_THROW || in_ctype == JS_C_RETURN) {
					iself->fCValue = iself->fFrame.fFC.uTry.fCValue;/* JS_C_THROW, JS_C_RETURN */
				} else if (in_ctype == JS_C_BREAK) {
					iself->fCTarget = iself->fFrame.fFC.uTry.fCTarget;/* JS_C_BREAK */
					iself->fCDepth = iself->fFrame.fFC.uTry.fCDepth;/* JS_C_BREAK */
				} else {
					SLIM_ASSERT(in_ctype == JS_C_NORMAL);
				}
			} else if (iself->fFrame.fFC.uTry.fCType == JS_C_THROW ||
				iself->fFrame.fFC.uTry.fCType == JS_C_RETURN) {
				/* Abandon a result of try or catch */
				if (TJSValue_IsObj(&iself->fFrame.fFC.uTry.fCValue))
					TJSObject_GCUnlock(iself->fClass, TJSValue_Obj(&iself->fFrame.fFC.uTry.fCValue));
				TJSValue_Delete(&iself->fFrame.fFC.uTry.fCValue);
			}
			iTJSThread_PopFrameNoCall(iself, &stklen);
			SLIM_ASSERT(stklen >= 1);
			if (in_ctype == JS_C_NORMAL) {
				iself->fFrame.fPC++;
				iself->fFrame.fInstructionState = JS_INST_STATE_INIT;
				goto exit_while;
			}
			if (in_ctype == JS_C_BREAK)
				iself->fCDepth--;
			continue; /* JS_C_MAKEEMPTY, JS_C_THROW, JS_C_RETURN, JS_C_BREAK */

		default:
			SLIM_JS_DP(iself->fClass, ("TJSThread_Completion: not implemented"));
			goto exit_error;
		} /* switch end */

	} /* while end */
exit_while:
	TJSThread_SetCType(self, JS_C_NORMAL);
	if (stklen == 0) {
		if (in_ctype == JS_C_THROW || in_ctype == JS_C_RETURN)
			iself->fCType = in_ctype;
		SLIM_ASSERT(iself->fFrame.fFCType == JS_F_END || iself->fFrame.fFCType == JS_F_EMPTY);
/*		iself->fFrame.fFCType = JS_F_END;*/
	}
exit_while2:
	return;

exit_error:
	if (in_ctype == JS_C_RETURN || in_ctype == JS_C_THROW) {
		TJSThread_DeleteCValue(self);
	}
	TJSThread_SetFatalError(self);
}

/*
	return the last value of a stack.
	If the stack is empty, return undefined. 	
 */

void
TJSThread_Return(TJSThread self)
{
	iTJSThread *iself;

	iself = TJSThread_Lock(self);
	SLIM_ASSERT(!iTJSThread_CheckError(iself));
	TJSThread_CompletionReg(self, iself, JS_C_RETURN);
	TJSThread_Unlock(self);
}

void
TJSThread_ReturnSet(TJSThread self, TJSValue *in_v)
{
	iTJSThread *iself;

	SLIM_ASSERT(TJSValue_Type(in_v) <= JS_PRM_OBJECT);

	iself = TJSThread_Lock(self);
	SLIM_ASSERT(!iTJSThread_CheckError(iself));
	iTJSThread_SetCValue(iself, in_v);
	TJSThread_Completion(self, iself, JS_C_RETURN);
	TJSThread_Unlock(self);
}

void
TJSThread_ReturnSetBool(TJSThread self, slim_bool in_b)
{
	TJSValue v;
	TJSValue_SetBool(&v, in_b);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetObj(TJSThread self, TJSObject in_obj)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);
	TJSValue_SetObj(&v, classe, in_obj);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetTS(TJSThread self, TJSString in_ts)
{
	TJSValue v;

	TJSValue_SetJS(&v, in_ts);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetUndefined(TJSThread self)
{
	TJSValue v;
	TJSValue_SetUndefined(&v);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetNull(TJSThread self)
{
	TJSValue v;
	TJSValue_SetNull(&v);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetNaN(TJSThread self)
{
	TJSValue v;
	TJSValue_SetNaN(&v);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetInt(TJSThread self, slim_int in_i)
{
	TJSValue v;
	TJSValue_SetInt(&v, in_i);
	TJSThread_ReturnSet(self, &v);
}

slim_bool
TJSThread_ReturnPutSS(TJSThread self, slim_char *in_s, slim_int in_l)
{
	TJSString ts;
	ts = JSString_NewSS(in_s, in_l);
	if (!ts) {
		TJSThread_SetMemoryError(self);
		return slim_false;
	}
	TJSThread_ReturnSetTS(self, ts);
	return slim_true;
}

void
TJSThread_WouldBlock(TJSThread self)
{
	iTJSThread *iself;
	iself = TJSThread_Locate(self);
	SLIM_ASSERT(!iTJSThread_CheckBreakProgress(iself));
	iself->fThreadFlag |= JSTHREAD_FLAG_WOULDBLOCK;
	TJSThread_Unlocate(self);
}

void
TJSThread_IOSleep(TJSThread self)
{
	iTJSThread *iself;
	iself = TJSThread_Locate(self);
	SLIM_ASSERT(!iTJSThread_CheckBreakProgress(iself));
	iself->fThreadFlag |= JSTHREAD_FLAG_IOSLEEP;
	TJSThread_Unlocate(self);
}

void
TJSThread_ClearBreakProgress(TJSThread self)
{
	iTJSThread *iself;
	iself = TJSThread_Locate(self);
	/* Ugh: should clear MEMORYERROR and USERERROR ? */
	iself->fThreadFlag &= ~(JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP);
	TJSThread_Unlocate(self);
}

void
TJSThread_SetIgnoreTimeout(TJSThread self)
{
	iTJSThread *iself;
	iself = TJSThread_Locate(self);
	iself->fThreadFlag &= ~JSTHREAD_FLAG_TIMEOUT_POSTED;
	iself->fThreadFlag |= (JSTHREAD_FLAG_IGNORE_TIMEOUT|JSTHREAD_FLAG_ENABLE_LOOPCOUNT);
	TJSThread_Unlocate(self);
}

void
TJSThread_ResetElapsedTime(TJSThread self)
{
	iTJSThread *iself;
	iself = TJSThread_Locate(self);
	iself->fThreadFlag &= ~JSTHREAD_FLAG_TIMEOUT_POSTED;
	iself->fElapsedTime = 0;
	TJSThread_Unlocate(self);
}

/*
	check Array.prototype.toString(), etc. 
 */

slim_bool
TJSThread_CheckRecursion(TJSThread self, TJSObject in_this, TJSObject in_function)
{
	slim_int i, len;
	TArrayVisit visit;
	iTJSThread *iself;
	TJSFrame *iframe;

	iself = TJSThread_Locate(self);
	len = TJSFrameArray_BeginVisit(&iself->fStack, 0, &visit);
	for(i = 0; i < len; i++) {
		iframe = TJSFrameArray_VisitAt(&iself->fStack, i, &visit);
		if (iframe->fThis == in_this && iframe->fFObj == in_function)
			break;
	}
	if (len > 0)
		TJSFrameArray_EndVisit(&iself->fStack, &visit);
	TJSThread_Unlocate(self);
	return i < len;
}

slim_int
TJSThread_Result(TJSThread self, TJSValue *out_v)
{
	slim_int ctype;
	iTJSThread *iself;

	ctype = JS_C_NORMAL;
	TJSValue_SetUndefined(out_v);

	iself = TJSThread_Locate(self);
	if (!iTJSThread_CheckError(iself)) {
		if (iTJSThread_IsEnd(iself) || iTJSThread_IsEmpty(iself)) {
			ctype = iTJSThread_CType(iself);
			if (ctype == JS_C_THROW || ctype == JS_C_RETURN || ctype == JS_C_NORMAL) {
				*out_v = *iTJSThread_CValue(iself);
			} else {
				ctype = JS_C_NORMAL;
			}
		}
	}
	TJSThread_Unlocate(self);
	return ctype;
}

/* for workaround */
TJSObject
TJSThread_ContextObject(TJSThread self)
{
	return TJSContext_ContextObject(TJSThread_Context(self));
}

slim_int
TJSThread_CurrentLine(TJSThread self)
{
#ifdef SLIM_CONFIG_JS_DEBUG
	iTJSThread *iself;
	TJSFrame *frame;
	slim_int line, i, len, pc;
	TJSCode code;

	iself = TJSThread_Lock(self);
	line = -1;
	len = TJSFrameArray_Length(&iself->fStack);
	frame = &iself->fFrame;
	for(i = len; i >= 0; i--) {
		if (i < len)
			frame = TJSFrameArray_LockItem(&iself->fStack, i);
		if (frame->fFCType != JS_F_EMPTY && frame->fFCType != JS_F_END) {
			if (frame->fTJSFunction) {
				pc = frame->fPC;
				if (i < len && pc > 0)
					pc--;
				TJSFunction_GetItem(frame->fTJSFunction, pc, &code);
				line = code.uDebugInfo.fLine;
			}
		}
		if (i < len)
			TJSFrameArray_UnlockItem(&iself->fStack, i);
		if (line != -1)
			break;
	}
	TJSThread_Unlock(self);
	return line;
#else
	return 0;
#endif
}

#ifdef JS_CONFIG_CONSOLE
void
TJSThread_Display(TJSClass *in_class, TJSThread self)
{
	slim_char *s;
	iTJSThread *iself;
	TJSString buf;
	TJSStringFormatCookie cookie;

	if (!(JSConsole_DisplayFlag(in_class) & JSCONSOLE_DISPLAY_PROGRESS)
		|| !TJSThread_IsProgress(self))
		return;

	iself = TJSThread_Lock(self);
	buf = JSString_NewSS(slim_nil, 0);
	if (!buf)
		goto memory_error;
	TJSString_StartFormat(buf, &cookie);
	TJSString_FormatInt(buf, &cookie, TJSFrameArray_Length(&iself->fStack));
	TJSString_FormatCS(buf, &cookie, SLIM_T(": "));
	TJSString_FormatInt(buf, &cookie, iself->fFrame.fPC);
	TJSString_FormatCS(buf, &cookie, SLIM_T(" "));
	TJSString_FormatTJSRegArray(buf, &cookie, &iself->fFrame.fReg);
/*	SLIM_JS_DP(("  func obj = %d", iself->fFrame.fFObj));*/
	TJSString_EndFormat(buf, &cookie);

	s = TJSString_Lock(buf);
	SLIM_JS_DP(in_class, ("%s", s));
	TJSString_Unlock(buf);

	TJSString_Delete(buf);
memory_error:
	TJSThread_Unlock(self);
}
#endif /* JS_CONFIG_CONSOLE */

#ifdef JS_CONFIG_CONSOLE
void
TJSThread_DisplayResult(TJSClass *in_class, TJSThread self)
{
	slim_char *s;
	TJSValue v;
	TJSString ts;

	if (TJSThread_CheckError(self)) {
		SLIM_ASSERT(TJSThread_CheckMemoryError(self));
		SLIM_JS_DP(in_class, ("memory error"));
		return;
	}

	if (TJSThread_IsEnd(self) || TJSThread_IsEmpty(self)) {

		SLIM_JS_DP(in_class, ("== execute end =="));
		if (TJSThread_CType(self) == JS_C_THROW) {
			SLIM_JS_DP(in_class, ("uncaught exception"));
			TJSThread_CValue(self, &v);
			TJSValue_Display(in_class, &v);
			if (TJSValue_IsObj(&v) && JSErrorConstructor_Instanceof(in_class, TJSValue_Obj(&v))) {
				ts = TJSErrorObject_MakeString(self, TJSValue_Obj(&v));
				if (!ts)
					return;
				s = TJSString_Lock(ts);
				SLIM_JS_DP(in_class, ("%s", s));
				TJSString_Unlock(ts);
				TJSString_Delete(ts);
			}
		} else if (TJSThread_CType(self) == JS_C_RETURN) {
			SLIM_JS_DP(in_class, ("return value"));
			TJSThread_CValue(self, &v);
			TJSValue_Display(in_class, &v);
		} else {
			SLIM_JS_DP(in_class, ("no value"));
		}
	} else {
		SLIM_ASSERT(TJSThread_IsProgress(self));
		SLIM_JS_DP(in_class, ("progress"));
	}
}
#endif /* JS_CONFIG_CONSOLE */
#endif /* end !SLIM_CONFIG_LOOM */
