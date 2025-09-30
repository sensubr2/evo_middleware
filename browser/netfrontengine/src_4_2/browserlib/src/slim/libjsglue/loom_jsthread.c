/*
	loom_jsthread.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <slim/libwww.h> /* for TDOMValue_SetNewDOMString() */

#ifdef SLIM_CONFIG_USE_WEBGL
#include "slim/webgl/webgl_instance_peer.h"
#endif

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
	iself->fLine = 0;
	iself->fPageDepotScriptEngine=slim_nil;
	iself->fScriptPix=slim_nil;
#endif
	if (iself->fExecutionTimeout < 0 || (classe->fPostTimeoutDialogProc == slim_nil)) {
		iself->fThreadFlag |= (JSTHREAD_FLAG_IGNORE_TIMEOUT|JSTHREAD_FLAG_ENABLE_LOOPCOUNT);
	}
	iself->fElapsedTime = 0;
	iself->fURL = slim_nil;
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
JSThread_NewAndStartProgressiveParse(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag, slim_int in_charset)
{
	TJSThread thread;
	jsbFProgram *program;
	sii_bool ok;
	sii_int src_len;
	sii_wchar *src;
	sii_int charset;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_JSTHREAD);
	thread = JSThread_New(in_cnt);
	if (thread == sii_nil) {
		SLIM_FROM_POP();
		return slim_nil;
	}
	program = jsbFProgram_NewAsProgram((jsbFThread*)thread->fThread);
	if (program == sii_nil)
		goto failed_0;
	if (in_charset < 0) {
		charset = TJSThread_SIICharSet(thread);
	} else {
		charset = JSUtil_ConvertCharSetToSII(in_charset);
	}
	src = JSUtil_NewUTF16SSFromArchCharSetSS(in_s, in_len, charset, &src_len);
	if(src == slim_nil) 
		goto failed_1;
	ok = jsbFProgram_AppendText(program, src, src_len);
	JSUtil_DeleteUTF16SS(src);
	if (!ok)
		goto failed_1;
	JSThread_AttachParsingProgram(thread, program);
#ifdef SLIM_CONFIG_LOOM_DEBUG
	thread->fLine = in_line;
#endif
	SLIM_FROM_POP();
	return thread;


failed_1:
	jsbFProgram_Delete(program, (jsbFThread*)thread->fThread);
failed_0:
	TJSThread_Delete(thread);
	SLIM_FROM_POP();
	return slim_nil;
}

TJSThread
JSThread_NewSSX(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_charset, slim_int in_func_flag)
{
	TJSThread thrd;
	thrd = JSThread_NewAndStartProgressiveParse(in_cnt, in_s, in_len, in_line, in_codetype, in_func_flag, in_charset);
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

#ifdef SLIM_CONFIG_DEBUG
slim_int
TJSThread_CharSet(TJSThread self)
{
	return TJSContext_CharSet(self->fContext);
}

#ifdef SLIM_CONFIG_DEBUG
sii_int
TJSThread_SIICharSet(TJSThread self)
{
	return TJSContext_SIICharSet(self->fContext);
}
#endif

slim_bool
TJSThread_CheckBreakProgress(TJSThread self)
{
	return (self->fThreadFlag & JSTHREAD_FLAG_BREAKPROGRESS);
}

slim_bool
TJSThread_CheckRestartProgress(TJSThread self)
{
	return (self->fThreadFlag & JSTHREAD_FLAG_RESTARTPROGRESS);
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
#endif /* end SLIM_CONFIG_DEBUG */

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
	jsbFThread *js_thread;

	if ((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) != 0)
		return;
	SLIM_ASSERT(self->fThread);
	js_thread = (jsbFThread*)self->fThread;

	if (self->fParsingProgram != slim_nil) {
		jsbFProgram_Delete((jsbFProgram*)self->fParsingProgram, js_thread);
		self->fParsingProgram = slim_nil;
	}
	if (self->fThread != slim_nil) {
		jsbFThread_Delete(js_thread);
		self->fThread = slim_nil;
	}
	if (self->fURL) {
		TURLString_Delete(self->fURL);
		self->fURL = slim_nil;
	}
	self->fThreadFlag |= JSTHREAD_FLAG_TIDIED;
}

static void
TJSThread_TidyPageThread(TJSThread self)
{
	/* if not started by JSBind_StartEventThread(), call TJSThread_Tidy() */\
	/* if started by JSBind_StartEventThread(), resource will be free in JSBind_StopEventThread() */
	if ((self->fThreadFlag & JSTHREAD_FLAG_STARTEDBYEVENT) == 0) {
		TJSThread_Tidy(self);
	}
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
	v = jsFStack_GetAt(&state->fStack, index);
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
	v = jsFStack_GetAt(&state->fStack, index);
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

#ifdef SLIM_CONFIG_DEBUG
TJSClass*
TJSThread_JSClass(TJSThread self)
{
	return self->fClass;
}
#endif /* end SLIM_CONFIG_DEBUG */

TJSRegArray*
TJSThread_LockReg(TJSThread self)
{
	SLIM_ASSERT((self->fThreadFlag & JSTHREAD_FLAG_TIDIED) == 0);
	return (TJSRegArray*)self->fThread; /* ugh!; TDOMArgs is same to jsFState */
}

#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
static slim_char*
slim_strncp_wchar_to_char(sii_wchar *in_s, slim_int in_n)
{
	slim_int s,ret_counter;
	slim_char *ret;
	if (in_n <= 0)
		return 0;
	
	ret=(slim_char *)slim_memory_alloc((in_n + 1) * sizeof(slim_char));
	s = 0;
	ret_counter=0;
	while (s < in_n) {
		if (in_s[s] != SLIM_C('\0')) {
			ret[ret_counter]=in_s[s];
			ret_counter++;
		} 
	s++;
	}
	ret[ret_counter]=0;
	return  ret;
}
#endif /*SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS*/

static slim_int
TJSThread_ProgressX(TJSThread self, slim_int in_start_tick)
{
	SII_ROM jsFObjectClass *cls;
	TJSClass *js_cls;
	jsbFThread *thread;
	jsFValue v, propname;
	jsFCellObject *err_obj;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	jsFCellString *err_msg;
	TDOMBind* bind;
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
	slim_char*mess;
#endif /*SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS*/

#endif

#ifdef SLIM_CONFIG_LOOM_DEBUG
	TJSDebugInfo debug_info;
#endif
	slim_int err;
	slim_bool restart;
	slim_bool gc;
	
#ifdef SLIM_CONFIG_LOOM_DEBUG
	debug_info.fPane = slim_nil;
	debug_info.fMessage = sii_nil;
	debug_info.fMessageLen = 0;
	debug_info.fScriptPix = slim_nil;
#endif
	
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
	err = jsbFThread_Progress(thread);
	switch (err) {
	case jsbFThread_E_POLL_CONTINUE:
		restart = self->fThreadFlag & JSTHREAD_FLAG_RESTARTPROGRESS;
		if (restart) {
			self->fThreadFlag &= ~JSTHREAD_FLAG_RESTARTPROGRESS;
		}
		/* Invoke GC if memory usage increases over headroom */
		js_cls = TJSThread_JSClass(self);
		if (JSGC_ExceedGCHeadroom(js_cls)) {
			gc = JSGC_CollectYoung(js_cls);
			/* CAUTION: This function is not interested in a result of GC. */
			SLIM_ASSERT(gc || (!gc));
		}
		if (slimGetTickCount() < TJSThread_ProgressLimitTime(self) && !restart) {
			goto start;
		}
		err = SLIM_E_WOULDBLOCK;
		break;
	case jsbFThread_E_OK:
/*		SII_DP(("jsbFThread_Progress: 0x%08x jsbFThread_E_OK", self->fThread));*/
		TJSThread_TidyPageThread(self);
		self->fThreadFlag |= JSTHREAD_FLAG_FINISH;
		err = SLIM_E_OK;
		break;
	case jsbFThread_E_EXCEPTION:
		SII_DP(("jsbFThread_Progress: 0x%08x jsbFThread_E_EXCEPTION", self->fThread));
		v = jsFState_StackGetAt(sii_reint_cast(jsFState *, thread), -1);
		if (jsFValue_IsObject(v)) {
			cls = jsFCellObject_ObjectClass(jsFValue_GetObject(v));
			err = SLIM_JSDEBUGS;
			if (cls == &jsFCellErrorObject_gClass) {
				err = SLIM_JSDEBUG_ERROR;
			} else if (cls == &jsFCellEvalErrorObject_gClass) {
				err = SLIM_JSDEBUG_EVALERROR;
			} else if (cls == &jsFCellRangeErrorObject_gClass) {
				err = SLIM_JSDEBUG_RANGEERROR;
			} else if (cls == &jsFCellRefErrorObject_gClass) {
				err = SLIM_JSDEBUG_REFERROR;
			} else if (cls == &jsFCellSyntaxErrorObject_gClass){
				err = SLIM_JSDEBUG_SYNTAXERROR;
			} else if (cls == &jsFCellTypeErrorObject_gClass) {
				err = SLIM_JSDEBUG_TYPEERROR;
			} else if (cls == &jsFCellURIErrorObject_gClass) {
				err = SLIM_JSDEBUG_URIERROR;
			}
			if (err != SLIM_JSDEBUGS) {
				err_obj = jsFValue_GetObject(v);
				propname = jsFValue_ValueOfString(jsFState_StockIdent(sii_reint_cast(jsFState *, thread), SII_VCID_JSID_message));
				v = jsFCellObject_Get(err_obj, sii_reint_cast(jsFState *, thread), propname);
				
#ifdef SLIM_CONFIG_LOOM_DEBUG	
				debug_info.fType = err;
				debug_info.fLineNumber = sii_reint_cast(jsFState *, thread)->fLastLineNumber + (self->fLine);
				debug_info.fLinePosition = sii_reint_cast(jsFState *, thread)->fLastPos;
				debug_info.fScriptPix = (slim_pix)sii_reint_cast(jsFState *, thread)->fScriptPix;
				if(self->fPageDepotScriptEngine)
				{
					bind = &((TPageDepotScriptEngine*)self->fPageDepotScriptEngine)->fDOMBind;
					if (bind->fSelfPane)
						debug_info.fPane = (slim_opaque)bind->fSelfPane;
				}
				if (jsFValue_IsString(v)) 
				{
					err_msg = jsFValue_GetString(v);
					debug_info.fMessage = jsFCellString_GetBuffer(err_msg);
					debug_info.fMessageLen = jsFCellString_Length(err_msg);
				}
				JS_DebugProc(self->fClass, &debug_info);	
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
		if(debug_info.fPane){
				mess=	slim_strncp_wchar_to_char(debug_info.fMessage,debug_info.fMessageLen);
			
#ifdef STB_PATCHES_ST20
				TBrowser_PostContentError((TBrowser*)bind->fClass->fBrowser, (TBrowserPane*)debug_info.fPane,
						SLIM_HTTP_E_CONTENT_EXCEPTION,-1,
						TBrowserPane_URL((TBrowserPane*)debug_info.fPane),slim_false,
						slim_false, slim_false,
						String_NewSSX(mess,slim_strlen(mess),slim_false));
#else /* STB_PATCHES_ST20 */
				TBrowser_PostContentError((slim_opaque)bind->fClass->fBrowser,debug_info.fPane,
						SLIM_HTTP_E_CONTENT_EXCEPTION,-1,
						TBrowserPane_URL(debug_info.fPane),slim_false,
						slim_false, slim_false,
						String_NewSSX(mess,slim_strlen(mess),slim_false));
#endif /* STB_PATCHES_ST20 */
				
			slim_memory_free(mess);
		}
#endif /*SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS*/
#endif /* SLIM_CONFIG_LOOM_DEBUG */
			}
		}
		/* exception thrown */
		err = SLIM_E_GENERIC;
		break;
	default:
		SLIM_ASSERT(0); /* ugh!; */
		/* FALL THROUGH */
	case jsbFThread_E_FATAL:
		SII_DP(("jsbFThread_Progress: 0x%08x %d", self->fThread, err));
		TJSThread_TidyPageThread(self);
		self->fThreadFlag |= JSTHREAD_FLAG_MEMORYERROR;
		err = SLIM_E_NOMEM;
		break;
	}
#ifdef SLIM_CONFIG_USE_WEBGL
	WebGL_onJSThreadFinished(((TDOMBind*)TJSContext_UserData(self->fContext))->fSelfPane);
#endif
	return err;
}

static slim_int
TJSThread_ProgressiveParse(TJSThread self, slim_int in_max_stay)
{
	jsbFThread *js_thread;
	jsbFProgram *program;
	slim_int start_tick;
	sii_bool ok;
	jsbFProgram_EPoll parser_poll;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	jsFCellString *errmsg;
	TJSDebugInfo debug_info;
	jsFParser *parser;
	TDOMBind *bind;
#endif

#ifdef SLIM_CONFIG_LOOM_DEBUG
	debug_info.fPane = slim_nil;
	debug_info.fMessage = slim_nil;
	debug_info.fMessageLen = 0;
	debug_info.fScriptPix = slim_nil;	
#endif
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
/*		SLIM_DP(("jsbFProgram_ParserProgress: %d", parser_poll));*/

#ifdef SLIM_CONFIG_LOOM_DEBUG
		switch (parser_poll) {
		case jsbFProgram_POLL_ERROR_SYNTAX:
			errmsg = jsFProgram_MakeLastErrorMessage(program);
			debug_info.fType = SLIM_JSDEBUG_SYNTAXERROR;
			debug_info.fMessage = jsFCellString_GetBuffer(errmsg);
			debug_info.fMessageLen = jsFCellString_Length(errmsg);
			parser = sii_down_cast(jsFProgram *, program)->fParser;
			if (parser) {
				debug_info.fLineNumber = jsFParser_GetLineNumber(parser) + self->fLine;
				debug_info.fLinePosition = jsFParser_GetLinePos(parser) + 1;
				debug_info.fScriptPix = self->fScriptPix;
				bind = &((TPageDepotScriptEngine*)self->fPageDepotScriptEngine)->fDOMBind;
				debug_info.fPane = (slim_opaque)bind->fSelfPane;
			}
			JS_DebugProc(self->fClass, &debug_info);
			break;
		case jsbFProgram_POLL_ERROR_FATAL:
			errmsg = jsFProgram_MakeLastErrorMessage(program);
			debug_info.fType = SLIM_JSDEBUG_SYNTAXERROR;
			debug_info.fMessage = jsFCellString_GetBuffer(errmsg);
			debug_info.fMessageLen = jsFCellString_Length(errmsg);
			/*debug_info.fLineNumber = jsFParser_GetLineNumber(sii_down_cast(jsFProgram *, program)->fParser) + self->fLine;
			debug_info.fLinePosition = jsFParser_GetLinePos(sii_down_cast(jsFProgram *, program)->fParser) + 1;	*/
			parser = sii_down_cast(jsFProgram *, program)->fParser;
			if (parser) {
				debug_info.fLineNumber = jsFParser_GetLineNumber(parser) + self->fLine;
				debug_info.fLinePosition = jsFParser_GetLinePos(parser) + 1;
				debug_info.fScriptPix = self->fScriptPix;
				bind = &((TPageDepotScriptEngine*)self->fPageDepotScriptEngine)->fDOMBind;
				debug_info.fPane = (slim_opaque)bind->fSelfPane;
			}
			JS_DebugProc(self->fClass, &debug_info);
			break;
		default:
			SLIM_ASSERT_MSG(sii_false, "never reach.");
		}
#endif
		goto failed;
	}

	js_thread = (jsbFThread*)self->fThread;
	ok = jsbFThread_Start(js_thread, program);
	/*SII_DP(("jsbFThread_Start: 0x%08x %d", self->fThread, ok));*/
	if (ok) {
		jsbFProgram_Delete(program, js_thread);
		JSThread_RemoveParsingProgram(self);
		SLIM_FROM_POP();
		return SLIM_E_OK;
	}

failed:
	js_thread = (jsbFThread*)self->fThread;
	jsbFProgram_Delete(program, js_thread);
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
	err = TJSThread_ProgressX(self, start_tick);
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
	v = jsFStack_GetAt(&state->fStack, index);
	if (jsFValue_IsUndefined(v)) {
		obj = jsFState_NewCellFrameUserDataObject(state);
		v = jsFValue_ValueOfObject(obj);
		jsFStack_SetAt(&state->fStack, index, v);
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
	jsFStack_SetAt(&state->fStack, index, v);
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
	case JS_ERR_SYNTAXERROR:
		SLIM_DP(("TJSThread_SetNativeError() : syntax error"));
		break;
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
