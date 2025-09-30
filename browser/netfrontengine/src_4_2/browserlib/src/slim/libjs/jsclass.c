/*
	jsclass.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
#include <slim/libwww.h>
#endif

/* JS API */

static slim_bool
JS_FSInitialize(TJSClass *in_class)
{
	TFixedString fs;

	in_class->fFS_arguments = slim_nil;
	in_class->fFS_toString = slim_nil;
	in_class->fFS_valueOf = slim_nil;
	in_class->fFS_length = slim_nil;
	in_class->fFS_callee = slim_nil;
	in_class->fFS_constructor = slim_nil;
	in_class->fFS_prototype = slim_nil;

	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_arguments, SLIM_TKLEN_JSTOKEN_arguments);
	if (!fs)
		goto memory_error;
	in_class->fFS_arguments = fs;
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_toString, SLIM_TKLEN_JSTOKEN_toString);
	if (!fs)
		goto memory_error;
	in_class->fFS_toString = fs;
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_valueOf, SLIM_TKLEN_JSTOKEN_valueOf);
	if (!fs)
		goto memory_error;
	in_class->fFS_valueOf = fs;
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_length, SLIM_TKLEN_JSTOKEN_length);
	if (!fs)
		goto memory_error;
	in_class->fFS_length = fs;
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_callee, SLIM_TKLEN_JSTOKEN_callee);
	if (!fs)
		goto memory_error;
	in_class->fFS_callee = fs;
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_constructor, SLIM_TKLEN_JSTOKEN_constructor);
	if (!fs)
		goto memory_error;
	in_class->fFS_constructor = fs;
	fs = FixedString_NewSS(SLIM_TKNAM_JSTOKEN_prototype, SLIM_TKLEN_JSTOKEN_prototype);
	if (!fs)
		goto memory_error;
	in_class->fFS_prototype = fs;
	return slim_true;

memory_error:
	if (in_class->fFS_arguments)
		TFixedString_Delete(in_class->fFS_arguments);
	if (in_class->fFS_toString)
		TFixedString_Delete(in_class->fFS_toString);
	if (in_class->fFS_valueOf)
		TFixedString_Delete(in_class->fFS_valueOf);
	if (in_class->fFS_length)
		TFixedString_Delete(in_class->fFS_length);
	if (in_class->fFS_callee)
		TFixedString_Delete(in_class->fFS_callee);
	if (in_class->fFS_constructor)
		TFixedString_Delete(in_class->fFS_constructor);
	if (in_class->fFS_prototype)
		TFixedString_Delete(in_class->fFS_prototype);
	return slim_false;
}

static void
JS_FSFinalize(TJSClass *in_class)
{
	TFixedString_Delete(in_class->fFS_arguments);
	TFixedString_Delete(in_class->fFS_toString);
	TFixedString_Delete(in_class->fFS_valueOf);
	TFixedString_Delete(in_class->fFS_length);
	TFixedString_Delete(in_class->fFS_callee);
	TFixedString_Delete(in_class->fFS_constructor);
	TFixedString_Delete(in_class->fFS_prototype);
}

slim_bool
JS_Initialize(TJSClass *in_class, TI18NConverterClass *in_conv_class)
{
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fI18NConverterClass = in_conv_class;
	JSContext_Initialize(in_class);
	JSThread_Initialize(in_class);
	TJSExactTime_Initialize(&in_class->fExactTime);
	in_class->fExecutionTimeout = -1; /* ignore timeout */
	in_class->fMaxStayTime = 200;
	in_class->fGCDelayPeriod = JS_DEFAULT_GC_DELAY_PERIOD;
	in_class->fRequestGCTime = 0;
	in_class->fGCSweepMaxTime = JS_DEFAULT_GC_SWEEP_MAX_TIME;
	in_class->fMaxStayParseSteps = 2000;

	JS_SetClassTables(in_class);
#ifdef SLIM_CONFIG_USE_HOOK_FOR_JSGC
	in_class->fNotifyBeforeAllocObjectProc = slim_nil;
#endif
	in_class->fPostTimeoutDialogProc = slim_nil;
	in_class->fZapTimeoutRelatedCommandsProc = slim_nil;
	in_class->fUserData = slim_nil;

	SLIM_FROM_PUSH(SLIM_JS_FROM_JS);
#ifdef SLIM_CONFIG_REUSE_EMPTYSTRING
	in_class->fEmptyJSString = JSString_NewSS(slim_nil, 0);
	if (!in_class->fEmptyJSString) {
		SLIM_FROM_POP();
		return slim_false;
	}
#endif
	if (JS_FSInitialize(in_class)) {
		if (TJSObjectSet_Initialize(in_class)) {
			if (JSDebug_Initialize(in_class)) {
				if (RegExp_Initialize(&in_class->fRegExpClass)) {
					if (TJSOpaqueContainerList_Initialize(&in_class->fFunctionContainer)) {
						SLIM_FROM_POP();
						JSConsole_SetDisplayFlag(in_class, JSCONSOLE_DISPLAY_FUNCTION);
						return slim_true;
					}
					RegExp_Finalize(&in_class->fRegExpClass);
				}
				JSDebug_Finalize(in_class);
			}
			TJSObjectSet_Finalize(in_class);
		}
		JS_FSFinalize(in_class);
	}
	SLIM_FROM_POP();
	return slim_false;
}

void
JS_Finalize(TJSClass *in_class)
{
	JS_MakeEmpty(in_class);
	SLIM_ASSERT(TOpaqueList_Length(&in_class->fFunctionContainer.fBase) == 0);
	TJSOpaqueContainerList_Finalize(&in_class->fFunctionContainer);
	RegExp_Finalize(&in_class->fRegExpClass);
	JSDebug_Finalize(in_class);
	TJSObjectSet_Finalize(in_class);
	JS_FSFinalize(in_class);
	JSThread_Finalize(in_class);
	JSContext_Finalize(in_class);
#ifdef SLIM_CONFIG_REUSE_EMPTYSTRING
	TJSString_Delete(in_class->fEmptyJSString);
#endif
}

void
JS_MakeEmpty(TJSClass *in_class)
{
	SLIM_ASSERT(in_class->fUsedContext == 0);
	SLIM_ASSERT(TJSThread_First(in_class) == slim_nil);

	TJSObjectSet_MakeEmpty(in_class);
	in_class->fFlag &= ~JSCLASS_FLAG_JSSTRING_DIRTY_DEFAULTVALUE;
}

slim_int
JS_Progress(TJSClass *in_class, slim_int in_max_staytime, slim_int in_thread_staytime)
{
	TJSThread thrd;
	slim_bool b, restart;
	slim_int n, limittime;
	slim_int result;
/*	slim_int tick = slimGetTickCount(); */
#ifdef SLIM_CONFIG_DOM
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
	slim_bool is_yield;
#endif
#endif
#endif

	if (in_thread_staytime < 0) {
		thrd = TJSThread_First(in_class);
		n = 0;
		while(thrd) {
			if (TJSThread_IsProgress(thrd) && !TJSThread_CheckMemoryError(thrd)) {
				n++;
			}
			thrd = TJSThread_Next(in_class, thrd);
		}
		if (n == 0)
			return SLIM_INT_MAX; /* idle */
		in_thread_staytime = in_max_staytime / n;
		if (in_thread_staytime == 0)
			in_thread_staytime = 1;
		SLIM_LOG_MSG(("Threads=%d, StayTime=%d", n, in_thread_staytime));
	}

	if (in_class->fProgressThread) {
		restart = slim_true;
		thrd = in_class->fProgressThread;
	} else {
		restart = slim_false;
		thrd = TJSThread_First(in_class);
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
		thrd = TJSThread_Next(in_class, thrd);
#ifdef SLIM_CONFIG_DOM
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		is_yield = slimIsYielding();
		if (is_yield) {
			SLIM_LOG_MSG(("Yielding... fProgressThread=%d", thrd));
			in_class->fProgressThread = thrd;
			break;
		}
#endif
#endif
#endif
		if (slimGetTickCount() - limittime > 0) {
			SLIM_LOG_MSG(("Timeup... fProgressThread=%d", thrd));
			in_class->fProgressThread = thrd;
			break;
		}
		if (restart && thrd == slim_nil) {
			thrd = TJSThread_First(in_class);
			restart = slim_false;
		}
		if (thrd == in_class->fProgressThread)
			break;
	}
/*	SLIM_DP(("[total = %d]", slimGetTickCount() - tick)); */
	return (b) ? 0 /* busy */ : SLIM_INT_MAX /* idle or iosleep */;
}
#endif /* end !SLIM_CONFIG_LOOM */
