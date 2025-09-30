/*
	loom_jsthread.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <slim/libwww.h> /* for TDOMValue_SetNewDOMString() */

/* #define iTJSThread_CheckError(iself) (iTJSThread_CType(iself) >= JS_C_USERERROR && iTJSThread_CType(iself) <= JS_C_MEMORYERROR) */
#define TJSThread_CheckError(iself) TJSThread_CheckMemoryError((iself))

static slim_int TJSThread_ProgressiveParse(TJSThread self, slim_int in_max_stay);

static void
TJSThread_SetNext(TJSClass *in_class, TJSThread self, TJSThread in_next)
{
	if (self) {
		self->fNext = in_next;
	} else {
		in_class->fThreadFirst = in_next;
	}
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

static void
TJSThread_Remove(TJSClass *in_classe, TJSThread self)
{
	/* SLIM_ASSERT(TJSThread_IsEmpty(self)); */ /* ugh!; how to check ? */
	TJSThread_RemoveList(in_classe, self);
	sii_memory_free(self);
}

/* API */
TJSThread
JSThread_New(TJSContext in_context)
{
	iTJSThread *iself;
	TJSClass *classe;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSTHREAD);
	iself = sii_memory_alloc(sizeof(iTJSThread));
	if (iself == sii_nil) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	iself->fThread = (slim_opaque)jsbFThread_New((jsbFHostContext*)in_context->fHostContext);
	if (iself->fThread == sii_nil) {
		sii_memory_free(iself);
		SLIM_FROM_POP();
		return slim_nil;
	}
	classe = TJSContext_JSClass(in_context);
	jsbFThread_SetUserData((jsbFThread*)iself->fThread, (sii_opaque)iself);
	iself->fContext = in_context;
	iself->fClass = TJSContext_JSClass(in_context);
	iself->fThreadFlag = SLIM_FLAG_NONE;
	iself->fExecutionTimeout = classe->fExecutionTimeout;
	iself->fErrorObj = slim_nil;
	iself->fException = slim_false;
	iself->fParsingProgram = slim_nil;
	iself->fWorker = slim_false;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	iself->fLine = -1;
#endif
	if (iself->fExecutionTimeout < 0 || (classe->fPostTimeoutDialogProc == slim_nil)) {
		iself->fThreadFlag |= (JSTHREAD_FLAG_IGNORE_TIMEOUT|JSTHREAD_FLAG_ENABLE_LOOPCOUNT);
	}
	iself->fElapsedTime = 0;
	TJSThread_SetNext(classe, iself, TJSThread_First(classe));
	classe->fThreadFirst = iself;
	SLIM_FROM_POP();
	return (TJSThread)iself;
}

static void
JSThread_AttachParsingProgram(TJSThread self, jsbFProgram *in_program)
{
	SLIM_ASSERT(!self->fParsingProgram);
	self->fParsingProgram = (slim_opaque)in_program;
	JSGC_SuspendGC(self->fClass);
}

static void
JSThread_RemoveParsingProgram(TJSThread self)
{
	SLIM_ASSERT(self->fParsingProgram);
	self->fParsingProgram = slim_nil;
	JSGC_ResumeGC(self->fClass);
}

TJSThread
JSThread_NewAndStartProgressiveParse(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag)
{
	TJSThread thread;
	FString *source;
	jsbFProgram *program;
	sii_bool ok;
	sii_int src_len;
	sii_wchar *src;
	slim_int charset;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSTHREAD);
	thread = JSThread_New(in_cnt);
	if (thread == sii_nil) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	program = jsbFProgram_NewAsProgram((jsbFThread*)thread->fThread);
	if (program == sii_nil)
		goto failed_0;
	charset = TJSThread_CharSet(thread);
	src = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_len, charset, &src_len);
	if(src == slim_nil) 
		goto failed_1;
	source = FString_NewSS(src, src_len);
	JSUtil_DeleteUTF16SS(src);
	if(source == slim_nil)
		goto failed_1;
	ok = jsbFProgram_AppendText(program, source);
	if (!ok) {
		FString_Delete(source);
		goto failed_1;
	}
	JSThread_AttachParsingProgram(thread, program);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	thread->fLine = in_line;
#endif
	SLIM_FROM_POP();
	return thread;


failed_1:
	jsbFProgram_Delete(program);
failed_0:
	TJSThread_Delete(thread);
	SLIM_FROM_POP();
	return slim_nil;
}

TJSThread
JSThread_NewSS(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag)
{
	TJSThread thrd;
	thrd = JSThread_NewAndStartProgressiveParse(in_cnt, in_s, in_len, in_line, in_codetype, in_func_flag);
	if (thrd != slim_nil) {
		switch (TJSThread_ProgressiveParse(thrd, JS_SSPARSE_MAXSTAY)) {
		case SLIM_E_WOULDBLOCK: case SLIM_E_OK:
			break;
		default: /* SLIM_E_GENERIC */
			TJSThread_Delete(thrd);
			thrd = slim_nil;
		}
	}
	return thrd;
}

slim_bool
TJSThread_Begin(TJSThread self)
{
	return slim_true; /* do nothing.. ok ? */
}

void
TJSThread_BeginVisitCode(TJSThread self)
{
	/* do nothing.. ok ? */
}

slim_int
TJSThread_CharSet(TJSThread self)
{
	return TJSContext_CharSet(self->fContext);
}

slim_bool
TJSThread_CheckBreakProgress(TJSThread self)
{
	return (self->fThreadFlag & JSTHREAD_FLAG_BREAKPROGRESS);
}

slim_bool
TJSThread_CheckESMPIgnoreAssignNegVal(TJSThread self) /*, TJSObject in_obj, slim_int in_interface, slim_char in_c, slim_int *out_flag);*/
{
	SLIM_DP(("LOOM(Silkworm) limitation : no ESMP support (runtime check doesn't work)")); /* ESMP: not supported. todo: notify out of support */
	return slim_false;
}

slim_bool
TJSThread_CheckESMPStrictReadOnly(TJSThread self)
{
	SLIM_DP(("LOOM(Silkworm) limitation : no ESMP support (runtime check doesn't work)")); /* ESMP: not supported. todo: notify out of support */
	return slim_false;
}

slim_bool
TJSThread_CheckMemoryError(TJSThread self)
{
	return (self->fThreadFlag & JSTHREAD_FLAG_MEMORYERROR);
}

slim_bool
TJSThread_CheckSupportESMP(TJSThread self)
{
#if 0
	SLIM_DP(("LOOM(Silkworm) limitation : no ESMP support (runtime check doesn't work)")); /* ESMP: not supported. todo: notify out of support */
#endif
	return slim_false;
}

TJSContext
TJSThread_Context(TJSThread self)
{
	return self->fContext;
}

TJSObject
TJSThread_ContextObject(TJSThread self)
{
	return TJSContext_ContextObject(self->fContext);
}

slim_int
TJSThread_CType(TJSThread self)
{
	return (self->fThreadFlag & JSTHREAD_FLAG_FINISH) ? JS_C_RETURN : !JS_C_RETURN;
}

void
TJSThread_CValue(TJSThread self, TDOMValue *out_v)
{
	jsFState *s;

	s = (jsFState*)self->fThread;
	if (self->fThreadFlag & JSTHREAD_FLAG_TIDIED) {
		/* CAUTION: TJSThread is tidied because of a fatal error. */
		*((jsFValue *)out_v) = jsFValue_ValueOfError();
	} else {
		if (!jsFState_IsStackEmpty(s)) {
			*((jsFValue *)out_v) = jsFState_StackGetAt(s, -1);
		} else {
			*((jsFValue *)out_v) = jsFValue_ValueOfUndefined(); /* Ugh!: undefined ? */
		}
	}
}

static void
TJSThread_Tidy(TJSThread self)
{
	if ((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) != 0)
		return;
	SLIM_ASSERT(self->fThread);

	if (self->fParsingProgram != slim_nil) {
		jsbFProgram_Delete((jsbFProgram*)self->fParsingProgram);
		self->fParsingProgram = slim_nil;
	}
	if (self->fThread != slim_nil) {
		jsbFThread_Delete((jsbFThread*)self->fThread);
		self->fThread = slim_nil;
	}
	self->fThreadFlag |= JSTHREAD_FLAG_TIDIED;
}

void
TJSThread_Delete(TJSThread self)
{
	TJSThread_Tidy(self);
	TJSThread_Remove(TJSThread_JSClass(self), self);
}

void
TJSThread_End(TJSThread self)
{
	/* symmetric with TJSThread_Begin() */
	/* do nothing.. ok ? */
}

void
TJSThread_EndVisitCode(TJSThread self)
{
	/* symmetric with TJSThread_BeginVisitCode() */
	/* do nothing.. ok ? */
}

slim_opaque
TJSThread_FrameUserData(TJSThread self, slim_int in_i)
{
	jsFState *state;
	sii_int index;
	jsFValue v;
	jsFCellObject *obj;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self->fThread);
	index = jsFState_CurrentContext(state)->fStackBase + 1; /* [loom] shift 1 for FrameUserData/FrameUserData */
	v = jsFStack_GetAt(&state->fContextChain.fStack, index);
	if (jsFValue_IsUndefined(v)) {
		return slim_nil; /* ? */
	} else {
		obj = jsFValue_GetObject(v);
		/* TODO: assert */
	}
	return jsFCellFrameUserDataObject_FrameUserData(obj, in_i);
}

slim_int
TJSThread_FrameUserState(TJSThread self)
{
	jsFState *state;
	sii_int index;
	jsFValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self->fThread);
	index = jsFState_CurrentContext(state)->fStackBase;
	v = jsFStack_GetAt(&state->fContextChain.fStack, index);
	SLIM_ASSERT(jsFValue_IsNumberInteger(v));
	return jsFValue_GetNumberInteger(v);
}

void
TJSThread_IOSleep(TJSThread self)
{
	self->fThreadFlag |= JSTHREAD_FLAG_IOSLEEP;
}

slim_bool
TJSThread_IsProgress(TJSThread self)
{
	return (!(self->fThreadFlag & (JSTHREAD_FLAG_FINISH | JSTHREAD_FLAG_TIDIED)) &&
		/* (self->fErrorObj == slim_nil) && */
		((self->fParsingProgram != slim_nil) ||
		 (jsFState_CurrentContext(sii_reint_cast(jsFState *, self->fThread))->fFunction != sii_nil))); /* TODO: [loom] use macro ? */
}

TJSClass*
TJSThread_JSClass(TJSThread self)
{
	return self->fClass;
}

TJSRegArray*
TJSThread_LockReg(TJSThread self)
{
	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	return (TJSRegArray*)self->fThread; /* ugh!; TDOMArgs is same to jsFState */
}

static slim_int
TJSThread_ProgressX(TJSThread self)
{
	jsbFThread *thread;
	slim_int err;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	thread = (jsbFThread*)self->fThread;
start:
	SLIM_ASSERT(self->fErrorObj == slim_nil);
	if (self->fThreadFlag & JSTHREAD_FLAG_WOULDBLOCK) {
		self->fThreadFlag &= ~(JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP);
		return SLIM_E_WOULDBLOCK; /* wouldblock */
	} else if (self->fThreadFlag & JSTHREAD_FLAG_IOSLEEP) {
		self->fThreadFlag &= ~(JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP);
		return SLIM_E_IOSLEEP; /* I/O sleep */
	}
	((jsFState*)thread)->fFlag &= ~jsFState_FLAG_POLL_CONTINUE; /* Ugh!: [loom] temp */
	/* Ugh!: [loom] mark for GC */
	self->fClass->fFlag |= JSCLASS_FLAG_SCRIPT_EXECUTED;
	err = jsbFThread_Progress(thread);
	switch (err) {
	case jsbFThread_E_POLL_CONTINUE:
		if (slimGetTickCount() < TJSThread_ProgressLimitTime(self))
			goto start;
		err = SLIM_E_WOULDBLOCK;
		break;
	case jsbFThread_E_OK:
		/* if not started by JSBind_StartEventThread(), call TJSThread_Tidy() */\
		/* if started by JSBind_StartEventThread(), resource will be free in JSBind_StopEventThread() */
		if ((self->fThreadFlag & JSTHREAD_FLAG_STARTEDBYEVENT) == 0) {
			TJSThread_Tidy(self);
		}
		self->fThreadFlag |= JSTHREAD_FLAG_FINISH;
		err = SLIM_E_OK;
		break;
	case jsbFThread_E_EXCEPTION:
		SII_DP(("jsbFThread_Progress: %d", err));
		/* exception thrown */
		err = SLIM_E_GENERIC;
		break;
	default:
		SLIM_ASSERT(0); /* ugh!; */
	case jsbFThread_E_FATAL:
		TJSThread_Tidy(self);
		self->fThreadFlag |= JSTHREAD_FLAG_MEMORYERROR;
		err = SLIM_E_NOMEM;
		break;
	}

	return err;
}

static slim_int
TJSThread_ProgressiveParse(TJSThread self, slim_int in_max_stay)
{
	jsbFProgram *program;
	slim_int start_tick;
	sii_bool ok;
	jsbFProgram_EPoll parser_poll;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSTHREAD_PARSE);
	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	program = (jsbFProgram*)self->fParsingProgram;
	SLIM_ASSERT(program != slim_nil);
	start_tick = slimGetTickCount();
	do {
		parser_poll = jsbFProgram_ParserProgress(program);
		if (parser_poll != jsbFProgram_POLL_CONTINUE)
			break;
		if (slimGetTickCount() - start_tick > in_max_stay) {
			SLIM_FROM_POP();
			return SLIM_E_WOULDBLOCK;
		}
	} while (slim_true);
	if(parser_poll != jsbFProgram_POLL_DONE) {
		/* TBD: handle syntax error */
		SLIM_DP(("jsbFProgram_ParserProgress: %d", parser_poll));

#ifdef SLIM_CONFIG_LOOM_DEBUG
		switch (parser_poll) {
		case jsbFProgram_POLL_ERROR_SYNTAX:
			SLIM_DP(("jsbFProgram_ParserProgress: Parser rejected at line: %d, pos: %d", self->fLine + jsFParser_GetLineNumber(sii_down_cast(jsFProgram *, program)->fParser), jsFParser_GetLinePos(sii_down_cast(jsFProgram *, program)->fParser) + 1));
			break;
		case jsbFProgram_POLL_ERROR_FATAL:
			SLIM_DP(("jsbFProgram_ParserProgress: Scanner rejected at line: %d, pos: %d", self->fLine + jsFParser_GetLineNumber(sii_down_cast(jsFProgram *, program)->fParser), jsFParser_GetLinePos(sii_down_cast(jsFProgram *, program)->fParser) + 1));
			break;
		default:
			SLIM_ASSERT_MSG(sii_false, "never reach.");
		}
#endif
		goto failed;
	}

	ok = jsbFThread_Start((jsbFThread*)self->fThread, program);
	SII_DP(("jsbFThread_Start: %d", ok));
	if (ok) {
		jsbFProgram_Delete(program);
		JSThread_RemoveParsingProgram(self);
		SLIM_FROM_POP();
		return SLIM_E_OK;
	}

failed:
	jsbFProgram_Delete(program);
	JSThread_RemoveParsingProgram(self);
	TJSThread_SetMemoryError(self);
	SLIM_FROM_POP();
	return SLIM_E_GENERIC;
}

slim_int
TJSThread_Progress(TJSThread self, slim_int in_max_stay)
{
	TJSClass *classe;
	slim_int err, start_tick;

	if (self->fParsingProgram != slim_nil) {
		start_tick = slimGetTickCount();
		err = TJSThread_ProgressiveParse(self, in_max_stay);
		if (err != SLIM_E_OK)
			return err;
		in_max_stay -= slimGetTickCount() - start_tick;
		if (in_max_stay <= 0)
			return SLIM_E_WOULDBLOCK;
		goto exec;
	}
	if (!TJSThread_IsProgress(self)) {
		return SLIM_E_OK;
	}
	classe = self->fClass;
	if (self->fThreadFlag & JSTHREAD_FLAG_TIMEOUT_POSTED) {
		/* still waiting for browser command that asks for user's action */
		err = SLIM_E_IOSLEEP;
		goto exit;
	} else if (!(self->fThreadFlag & JSTHREAD_FLAG_IGNORE_TIMEOUT)) {
		/* check execution timeout of script */
		if (self->fExecutionTimeout < self->fElapsedTime) {
			SLIM_ASSERT(classe->fPostTimeoutDialogProc != slim_nil);
			if ((*classe->fPostTimeoutDialogProc)((slim_opaque)self)) {
				self->fThreadFlag |= JSTHREAD_FLAG_TIMEOUT_POSTED;
				err = SLIM_E_IOSLEEP;
			} else {
				TJSThread_SetMemoryError(self);
				err = SLIM_E_NOMEM;
			}
			goto exit;
		}
	}
exec:
	start_tick = slimGetTickCount();
	self->fProgressLimitTime = start_tick + in_max_stay;
	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSTHREAD_PROGRESS);
	err = TJSThread_ProgressX(self);
	SLIM_FROM_POP();
	self->fElapsedTime += slimGetTickCount() - start_tick;
exit:
	return err;
}

slim_int
TJSThread_ProgressLimitTime(TJSThread self)
{
	return self->fProgressLimitTime;
}

void
TJSThread_ResetElapsedTime(TJSThread self)
{
	self->fThreadFlag &= ~JSTHREAD_FLAG_TIMEOUT_POSTED;
	self->fElapsedTime = 0;
}

void
TJSThread_ReturnSet(TJSThread self, TDOMValue *in_value)
{
	jsFState *state;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	state = sii_reint_cast(jsFState *, self->fThread);
	state->fFlag &= ~jsFState_FLAG_POLL_CONTINUE;
	/* NOTE: [loom] should be same as TJSThread_Completion */
	if (jsFCellObject_BelongsToFunctionProgressiveFXClass(jsFState_CurrentContext(state)->fFunction)) {
		jsFCellFunctionProgressiveFX_InvokeFinalize(state, jsFState_CurrentContext(state)->fFunction);
	}
	jsFState_DoReturn(state, *((jsFValue *)in_value));
}

void
TJSThread_ReturnSetBool(TJSThread self, slim_bool in_bool)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	v = jsFValue_ValueOfBoolean(in_bool);
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetInt(TJSThread self, slim_int in_int)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	v = jsFValue_ValueOfNumberInteger(in_int);
	TJSThread_ReturnSet(self, &v); /* ugh!; need range check ? */
}

void
TJSThread_ReturnSetNull(TJSThread self)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	v = jsFValue_ValueOfNull();
	TJSThread_ReturnSet(self, &v); /* ugh!; need range check ? */
}

void
TJSThread_ReturnSetObj(TJSThread self, TJSObject in_object)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	v = jsFValue_ValueOfObject(sii_reint_cast(jsFCellObject *, in_object));
	TJSThread_ReturnSet(self, &v); /* ugh!; need range check ? */
}

slim_bool
TJSThread_ReturnSetTS(TJSThread self, TJSString in_string)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	if (!TDOMValue_SetNewDOMString(self, &v, in_string)) {
		TJSThread_ReturnSetNull(self);
		return slim_false;
	}
	TJSThread_ReturnSet(self, &v);
	return slim_true;
}

void
TJSThread_ReturnSetUndefined(TJSThread self)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	v = jsFValue_ValueOfUndefined();
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_ReturnSetVoid(TJSThread self)
{
	TDOMValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	v = jsFValue_ValueOfVoid(); /* Ugh!: [loom] value of void is not a valid return value! */
	TJSThread_ReturnSet(self, &v);
}

void
TJSThread_SetFrameUserData(TJSThread self, slim_int in_x, slim_opaque in_userdata)
{
	jsFState *state;
	sii_int index;
	jsFValue v;
	jsFCellObject *obj;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self->fThread);
	index = jsFState_CurrentContext(state)->fStackBase + 1; /* [loom] shift 1 for FrameUserData/FrameUserData */
	v = jsFStack_GetAt(&state->fContextChain.fStack, index);
	if (jsFValue_IsUndefined(v)) {
		obj = jsFState_NewCellFrameUserDataObject(state);
		v = jsFValue_ValueOfObject(obj);
		jsFStack_SetAt(&state->fContextChain.fStack, index, v);
	} else {
		obj = jsFValue_GetObject(v);
		/* TODO: assert */
	}
	jsFCellFrameUserDataObject_SetFrameUserData(obj, in_x, in_userdata);
}

void
TJSThread_SetFrameUserState(TJSThread self, slim_int in_i)
{
	jsFState *state;
	sii_int index;
	jsFValue v;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	/* NOTE: [loom] this code depends on the stack layout of silkworm. */
	state = sii_reint_cast(jsFState *, self->fThread);
	index = jsFState_CurrentContext(state)->fStackBase;
	v = jsFValue_ValueOfNumberInteger(in_i); /* Ugh!: [loom] 31bit int? */
	jsFStack_SetAt(&state->fContextChain.fStack, index, v);
}

void
TJSThread_SetFrameUserDataDeleteProc(TJSThread self, jsframe_userdata_delete_proc in_delete_proc)
{
	jsbFObject *func;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	func = jsFState_CurrentContext((jsFState*)self->fThread)->fFunction;
	SLIM_ASSERT(jsFCellObject_BelongsToFunctionProgressiveFXClass(func));
	jsFCellFunctionProgressiveFX_SetFrameUserDataDeleteProc(func, in_delete_proc);
}

void
TJSThread_SetIgnoreTimeout(TJSThread self)
{
	self->fThreadFlag &= ~JSTHREAD_FLAG_TIMEOUT_POSTED;
	self->fThreadFlag |= (JSTHREAD_FLAG_IGNORE_TIMEOUT|JSTHREAD_FLAG_ENABLE_LOOPCOUNT);
}

void
TJSThread_SetMemoryError(TJSThread self)
{
	self->fThreadFlag |= JSTHREAD_FLAG_MEMORYERROR;
	/* iTJSThread_SetCType(iself, JS_C_MEMORYERROR); */
}

void
TJSThread_SetNativeError(TJSThread self, slim_int in_err_type) /* in_err_type: JS_ERR_TYPEERROR, JS_ERR_URIERROR, JS_ERR_ERROR */
{
	TJSObject obj;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);

#ifdef SLIM_CONFIG_JS_DEBUG
{
	slim_int type;
	switch(in_err_type) {
	case JS_ERR_TYPEERROR:
		SLIM_DP(("TJSThread_SetNativeError() : type error"));
		break;
	case JS_ERR_URIERROR:
		SLIM_DP(("TJSThread_SetNativeError() : uri error"));
		break;
	default:
		SLIM_ASSERT(0);
	}
}
#endif /* end SLIM_CONFIG_JS_DEBUG */

	obj = JSErrorObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK, in_err_type);
	if (obj) {
		TJSThread_SetUserErrorObject(self, obj);
		TJSThread_SetExceptionFlag(self);
		/* In Loom, TJSObject_GCUnlock() is called when the error object is set to Silkworm stack */
	}
}

void
TJSThread_SetUserErrorObject(TJSThread self, TJSObject in_err_obj)
{
	if (!TJSThread_CheckError(self)) {
		self->fThreadFlag |= JSTHREAD_FLAG_USERERROR;
		SLIM_ASSERT(!self->fErrorObj);
		self->fErrorObj = in_err_obj;
	}
}

slim_bool
TJSThread_ThrowError(TJSThread self)
{
	/* can't throw now.. */
	SLIM_ASSERT(self->fErrorObj != slim_nil);
	return slim_true;
}

void
TJSThread_UnlockReg(TJSThread self)
{
	/* do nothing */
}

void
TJSThread_WouldBlock(TJSThread self)
{
	self->fThreadFlag |= JSTHREAD_FLAG_WOULDBLOCK;
}

/* protected */
TJSThread
TJSThread_Next(TJSClass *in_class, TJSThread self)
{
	return self->fNext;
}

/* Loom expansion */
sii_bool
TJSThread_ErrorCheck(TJSThread self)
{
	jsFState *thrd;
	jsFCellObject *error_obj;

	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	thrd = (jsFState*)self->fThread;
	if (TJSThread_CheckMemoryError(self)) {
		jsFState_SetLastError(thrd, jsFState_E_FATAL);
		return sii_false;
	}
	error_obj = (jsFCellObject*)self->fErrorObj;
	if (error_obj == slim_nil)
		return sii_true;
	SLIM_ASSERT(self->fException);
	jsFState_PushObject(thrd, error_obj);
	jsFState_SetLastError(thrd, jsFState_E_EXCEPTION);
	TJSObject_GCUnlock(self->fClass, sii_reint_cast(TJSObject, error_obj));
	self->fException = slim_false;
	self->fErrorObj = slim_nil;
	self->fThreadFlag &= ~JSTHREAD_FLAG_USERERROR;
	return sii_false;
}

void
TJSThread_ClearMemoryError(TJSThread self)
{
	self->fThreadFlag &= ~JSTHREAD_FLAG_MEMORYERROR;
}

void TJSThread_SetExceptionFlag(TJSThread self)
{
	self->fException = slim_true;
}
#endif /* end SLIM_CONFIG_LOOM */
