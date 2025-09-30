/*
	loom_jsthread.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef LOOM_JS_THREAD_H
#define LOOM_JS_THREAD_H

SLIM_BEGIN_C_LINKAGE

struct iTJSThread_ {
    TJSClass *fClass;
    TJSContext fContext;
    slim_opaque fThread; /* [loom] jsbFThread */
	slim_int fThreadFlag;
	slim_int fExecutionTimeout; /* Maximum script run time */
	slim_int fElapsedTime; /* accumulated execution time of script */
    slim_int fProgressLimitTime;
    /* error handling */
    TJSObject fErrorObj;
    slim_bool fException;
    /* progressive parse */
    slim_opaque fParsingProgram;
	/* work thread flag */
	slim_bool fWorker;
#ifdef SLIM_CONFIG_LOOM_DEBUG
    slim_int fLine;
#endif
    /* objects */
    TJSThread fNext;
};

#define JSTHREAD_FLAG_WOULDBLOCK	   0x00000001
#define JSTHREAD_FLAG_IOSLEEP		   0x00000002
#define JSTHREAD_FLAG_MEMORYERROR	   0x00000004
#define JSTHREAD_FLAG_USERERROR		   0x00000008
#define JSTHREAD_FLAG_REQUESTGETTER	   0x00000020
#define JSTHREAD_FLAG_REQUESTSETTER	   0x00000040
#define JSTHREAD_FLAG_IGNORE_TIMEOUT   0x00000100
#define JSTHREAD_FLAG_TIMEOUT_POSTED   0x00000200
#define JSTHREAD_FLAG_ENABLE_LOOPCOUNT 0x00000400
#define JSTHREAD_FLAG_TIDIED           0x00000800
#define JSTHREAD_FLAG_FINISH           0x00001000 /* finish successfully */
#define JSTHREAD_FLAG_STARTEDBYEVENT   0x00004000 /* the thread is created by JSBind_StartEventThread(), and it must be deleted in JSBind_StopEventThread() */

#define JSTHREAD_FLAG_BREAKPROGRESS	(JSTHREAD_FLAG_WOULDBLOCK|JSTHREAD_FLAG_IOSLEEP|JSTHREAD_FLAG_MEMORYERROR|JSTHREAD_FLAG_USERERROR|JSTHREAD_FLAG_REQUESTGETTER|JSTHREAD_FLAG_REQUESTSETTER)

/* TJSThread */
TJSThread JSThread_New(TJSContext in_context);
TJSThread JSThread_NewAndStartProgressiveParse(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag);
TJSThread JSThread_NewSS(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag);
slim_bool TJSThread_Begin(TJSThread self);
void TJSThread_BeginVisitCode(TJSThread self);
slim_int TJSThread_CharSet(TJSThread self);
slim_bool TJSThread_CheckBreakProgress(TJSThread self);
slim_bool TJSThread_CheckESMPIgnoreAssignNegVal(TJSThread self); /*, TJSObject in_obj, slim_int in_interface, slim_char in_c, slim_int *out_flag);*/
slim_bool TJSThread_CheckESMPStrictReadOnly(TJSThread self);
slim_bool TJSThread_CheckMemoryError(TJSThread self);
slim_bool TJSThread_CheckSupportESMP(TJSThread self);
TJSContext TJSThread_Context(TJSThread self);
TJSObject TJSThread_ContextObject(TJSThread self);
slim_int TJSThread_CType(TJSThread self);
/* void TJSThread_CValue(TJSThread self, TJSValue *out_v); */ /* type change */
void TJSThread_Delete(TJSThread self);
void TJSThread_End(TJSThread self);
void TJSThread_EndVisitCode(TJSThread self);
slim_opaque TJSThread_FrameUserData(TJSThread self, slim_int in_i);
void TJSThread_IOSleep(TJSThread self);
slim_bool TJSThread_IsProgress(TJSThread self);
TJSClass* TJSThread_JSClass(TJSThread self);
TJSRegArray* TJSThread_LockReg(TJSThread self);
slim_int TJSThread_Progress(TJSThread self, slim_int in_max_stay);
slim_int TJSThread_ProgressLimitTime(TJSThread self);
void TJSThread_ResetElapsedTime(TJSThread self);
/*void TJSThread_ReturnSet(TJSThread self, TJSValue *in_value);*/ /* change argument type */
void TJSThread_ReturnSetBool(TJSThread self, slim_bool in_bool);
void TJSThread_ReturnSetInt(TJSThread self, slim_int in_int);
void TJSThread_ReturnSetNull(TJSThread self);
void TJSThread_ReturnSetObj(TJSThread self, TJSObject in_object);
/*void TJSThread_ReturnSetTS(TJSThread self, TJSString in_string);*/ /* change return type */
void TJSThread_ReturnSetUndefined(TJSThread self);
void TJSThread_ReturnSetVoid(TJSThread self);
void TJSThread_SetFrameUserData(TJSThread self, slim_int in_x, slim_opaque in_userdata);
void TJSThread_SetFrameUserDataDeleteProc(TJSThread self, jsframe_userdata_delete_proc in_delete_proc);
void TJSThread_SetIgnoreTimeout(TJSThread self);
void TJSThread_SetMemoryError(TJSThread self);
void TJSThread_SetNativeError(TJSThread self, slim_int in_err_type); /* in_err_type: JS_ERR_TYPEERROR, JS_ERR_URIERROR, JS_ERR_ERROR */
void TJSThread_SetUserErrorObject(TJSThread self, TJSObject in_err_obj);
slim_bool TJSThread_ThrowError(TJSThread self);
void TJSThread_UnlockReg(TJSThread self);
void TJSThread_WouldBlock(TJSThread self);
/* protected */
TJSThread TJSThread_Next(TJSClass *in_class, TJSThread self);

/* Loom expansion */
void TJSThread_ReturnSet(TJSThread self, jsFValue *in_value); /* argument type changed */
slim_bool TJSThread_ReturnSetTS(TJSThread self, TJSString in_string); /* return type changed */
void TJSThread_CValue(TJSThread self, jsFValue *out_v); /* argument type changed */
sii_bool TJSThread_ErrorCheck(TJSThread self);
void TJSThread_ClearMemoryError(TJSThread self);
void TJSThread_SetExceptionFlag(TJSThread self);

SLIM_END_C_LINKAGE
#endif /* end !LOOM_JS_THREAD_H */
