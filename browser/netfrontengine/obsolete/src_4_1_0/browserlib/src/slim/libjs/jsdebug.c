/*
	jsdebug.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

#ifdef JS_CONFIG_CONSOLE

void
JSConsole_SetDisplayFlag(TJSClass *in_class, slim_int in_flag)
{
	in_class->fConsoleDisplayFlag = in_flag;
}

slim_int
JSConsole_DisplayFlag(TJSClass *in_class)
{
	return in_class->fConsoleDisplayFlag;
}

void
TJSFunctionObject_Display(TJSClass *in_class, TJSObject self)
{
	TJSValue v;

	SLIM_ASSERT(self != js_obj_nil);
	TJSObject_Value(in_class, self, &v);
	SLIM_ASSERT(TJSValue_IsFunction(&v));
	TJSFunction_Display(in_class, TJSValue_Function(&v));
}

void
TJSRegArray_Display(TJSClass *in_class, TJSRegArray *self)
{
	slim_char *s;
	TJSStringFormatCookie cookie;
	TJSString buf;

	buf = JSString_NewSS(slim_nil, 0);
	if (!buf)
		return;
	TJSString_StartFormatt(buf, &cookie);
	TJSString_FormatTJSRegArray(buf, &cookie, self);
	TJSString_EndFormat(buf, &cookie);
	s = TJSString_Lock(buf);
	SLIM_JS_DP(in_class, ("%s", s));
	TJSString_Unlock(buf);
	TJSString_Delete(buf);
}
#endif

#ifdef JS_CONFIG_CONSOLE
void
TJSValue_Display(TJSClass *in_class, TJSValue *self)
{
	TJSStringFormatCookie cookie;
	TJSString buf;
	slim_char *s;

	buf = JSString_NewSS(slim_nil, 0);
	if (!buf)
		return;
	TJSString_StartFormat(buf, &cookie);
	TJSString_FormatTJSValue(buf, &cookie, self);
	TJSString_EndFormat(buf, &cookie);
	s = TJSString_Lock(buf);
	SLIM_JS_DP(in_class, ("%s", s));
	TJSString_Unlock(buf);
	TJSString_Delete(buf);
}
#endif /* JS_CONFIG_CONSOLE */

/* debug API */

slim_bool
JSDebug_Initialize(TJSClass *in_class)
{
#ifdef SLIM_CONFIG_JS_DEBUG
	in_class->fDebugCallFuncName = slim_nil;
	in_class->fThreadUsage = slim_nil;
#endif
	return slim_true;
}

void
JSDebug_Finalize(TJSClass *in_class)
{
}

/*
		Set a debug argument for TJSFunctionObject_InvokeCall(),
	TJSFunctionObject_InvokeConstruct(). 
		Really, it is used in TJSThread_PushFrame().
*/

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_SetCallFuncName(TJSClass *in_class, TFixedString in_id)
{
	in_class->fDebugCallFuncName = in_id;
}

void
JSDebug_NotifyCall(TJSThread self, iTJSThread *iself)
{
	TJSDebugInfo_Call info;
	TFixedString func_name;
	slim_int len;

	SLIM_ASSERT(TJSThread_IsProgress(self));

	if (!iself->fClass->fDebugProc)
		return;

	len = TJSFrameArray_Length(&iself->fStack);
	if (len < 1)
		return;

	info.fType = SLIM_JSDEBUG_NOTIFY_CALL;
	info.fClass = iself->fClass;
	info.fFuncName = iself->fClass->fDebugCallFuncName;
	info.fLine = TJSThread_CurrentLine(self);
	info.fStackDepth = TJSFrameArray_Length(&iself->fStack);
	info.fBreakStackDepth = iself->fBreakStackDepth;
	info.fUsage = iself->fUsage;
	info.fFrame = TJSFrameArray_LockItem(&iself->fStack, len - 1);
	info.fCalleeFrame = &iself->fFrame;
	(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
	iself->fBreakStackDepth = info.fBreakStackDepth;
	TJSFrameArray_UnlockItem(&iself->fStack, len - 1);

	func_name = slim_nil;
	if (iself->fClass->fDebugCallFuncName)
		func_name = FixedString_NewFS(iself->fClass->fDebugCallFuncName);
	TJSThread_FrameSetDebugData(self, (slim_opaque)func_name);
}

void
JSDebug_NotifyReturn(TJSThread self, iTJSThread *iself, js_ctype in_ctype, TFixedString in_id)
{
	TJSDebugInfo_Return info;
	TJSValue v;

	SLIM_ASSERT(TJSThread_IsProgress(self));

	if (!iself->fClass->fDebugProc)
		return;

	info.fType = SLIM_JSDEBUG_NOTIFY_RETURN;
	info.fClass = iself->fClass;
	info.fFuncName = in_id;
	info.fLine = TJSThread_CurrentLine(self);
	info.fStackDepth = TJSFrameArray_Length(&iself->fStack);
	info.fUsage = iself->fUsage;
	TJSThread_CValue(self, &v);
	info.fValue = &v;
	(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
	if (in_id)
		TFixedString_Delete(in_id);
}

void
JSDebug_NotifyError(TJSClass *in_class)
{
}

void
JSDebug_NotifyObject(TJSClass *in_class, TJSObject in_obj, slim_char *in_mes)
{
}

void
JSDebug_ThreadDumpCurrentSource(TJSThread self, iTJSThread *iself)
{
	TJSDebugInfo_Source info;
	TJSString source;
	TJSIDList *array;
	TJSFrame *frame;
	slim_pix pix;
	TJSString str;
	TJSStringFormatCookie cookie;
	TFixedString fs;
	slim_int i, len;
	TJSValue v;
	slim_char *s;

	SLIM_ASSERT(TJSThread_IsProgress(self));

	if (!iself->fClass->fDebugProc)
		return;

	frame = &iself->fFrame;
	info.fType = SLIM_JSDEBUG_DUMP_CURRENT_SOURCE;
	info.fClass = iself->fClass;
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	if (frame->fTJSFunction)
		source = TJSFunction_SourceString(frame->fTJSFunction);
	else
#endif
		source = slim_nil;
	if (source) {
		/* Display where the error occured. */
		info.fScriptSrc = TJSString_Lock(source);
		info.fOff = frame->fCurrentOfflen.off;
		info.fLen = frame->fCurrentOfflen.len;
		(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
		SLIM_DP(("JavaScript Source = %.*s", info.fLen, info.fScriptSrc + info.fOff));
		TJSString_Unlock(source);
	} else {
		info.fScriptSrc = SLIM_T("[native function]");
		info.fOff = 0;
		info.fLen = 0;
		(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
	}
	if (frame->fTJSFunction) {
		/* Display local variables. */
		SLIM_ASSERT(frame->fLocal);
		array = TJSFunction_LocalLock(frame->fTJSFunction);
		if (TJSIDList_Length(array) > 0) {
			pix = TJSIDList_First(array);
			str = JSString_NewCS(SLIM_T("var "));
			if (str) {
				TJSString_StartFormat(str, &cookie);
				for (i = 0; i < TJSIDList_Length(array); i++) {
					fs = TJSIDList_GetItem(array, pix);
					TJSObject_InvokeGetX(self, frame->fLocal, fs, JS_OBJECTGET_FLAG_NONE, &v);
					TJSString_FormatFS(str, &cookie, fs);
					TJSString_FormatCS(str, &cookie, SLIM_T("= "));
					TJSString_FormatTJSValue(str, &cookie, &v);
					if (i < TJSIDList_Length(array) - 1)
						TJSString_FormatCS(str, &cookie, SLIM_T(", "));
					else
						TJSString_FormatCS(str, &cookie, SLIM_T(";"));
					pix = TJSIDList_Next(array, pix);
				}
				len = TJSString_EndFormat(str, &cookie);
				s = TJSString_Lock(str);
				if (len > 500) {
					len = 500;
				}
				SLIM_JS_DP(iself->fClass, ("%.*s", len, s));
				TJSString_Unlock(str);
				TJSString_Delete(str);
			}
		}
		TJSFunction_LocalUnlock(frame->fTJSFunction);
	}
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_ThreadDumpScope(TJSThread self, iTJSThread *iself)
{
	TJSDebugInfo_Scope info;

	SLIM_ASSERT(TJSThread_IsProgress(self));
	if (!iself->fClass->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_DUMP_SCOPE;
	info.fClass = iself->fClass;
	info.fThread = self;
	info.fiThread = iself;
	(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
slim_bool
JSDebug_ThreadNotifyAssign(TJSThread self, iTJSThread *iself, TJSObject in_obj,
						   TFixedString in_prop, TJSValue *in_v)
{
	TJSDebugInfo_Assign info;

	SLIM_ASSERT(TJSThread_IsProgress(self));
	if (!iself->fClass->fDebugProc)
		return slim_true;
	info.fType = SLIM_JSDEBUG_NOTIFY_ASSIGN;
	info.fClass = iself->fClass;
	if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING)
		info.fDebugFlag = SLIM_JSDEBUG_FLAG_BREAKING;
	else
		info.fDebugFlag = SLIM_FLAG_NONE;
	info.fBreakStackDepth = iself->fBreakStackDepth;
	info.fCurrentStackDepth = TJSFrameArray_Length(&iself->fStack);
	info.fUsage = iself->fUsage;
	info.fObject = in_obj;
	info.fProp = in_prop;
	info.fValue = in_v;
	(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
	if (!(iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING) &&
		info.fDebugFlag & SLIM_JSDEBUG_FLAG_BREAKING) {
		JSDebug_ThreadDumpCurrentSource(self, iself);
		JSDebug_ThreadDumpScope(self, iself);
		info.fType = SLIM_JSDEBUG_DUMP_ASSIGN;
		(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
		SLIM_DP(("******** JavaScript BreakPoint !!!!!!!! ********"));
		SLIM_JS_DP(iself->fClass, ("******** JavaScript BreakPoint !!!!!!!! ********"));
	}
	if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING &&
		!(info.fDebugFlag & SLIM_JSDEBUG_FLAG_BREAKING)) {
		SLIM_DP(("******** JavaScript Continue !!!!!!!! ********"));
		SLIM_JS_DP(iself->fClass, ("******** JavaScript Continue !!!!!!!! ********"));
	}
	iself->fBreakStackDepth = info.fBreakStackDepth;
	if (info.fDebugFlag & SLIM_JSDEBUG_FLAG_BREAKING)
		iself->fFrame.fFrameFlag |= SLIM_JSFRAME_FLAG_BREAKING;
	else
		iself->fFrame.fFrameFlag &= ~SLIM_JSFRAME_FLAG_BREAKING;
	if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING) {
		TJSThread_WouldBlock(self); /* Wait until flag become none */
		return slim_false;
	}
	return slim_true;
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
slim_bool
JSDebug_ThreadNotifyBreakPoint(TJSThread self, iTJSThread *iself)
{
	TJSDebugInfo_BreakPoint info;
	SLIM_ASSERT(TJSThread_IsProgress(self));
	if (!iself->fClass->fDebugProc)
		return slim_true;
	info.fType = SLIM_JSDEBUG_NOTIFY_BREAKPOINT;
	info.fClass = iself->fClass;
	if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING)
		info.fDebugFlag = SLIM_JSDEBUG_FLAG_BREAKING;
	else
		info.fDebugFlag = SLIM_FLAG_NONE;
	if (TJSThread_CheckError(self))
		info.fDebugFlag |= SLIM_JSDEBUG_FLAG_THROW;
	info.fBreakStackDepth = iself->fBreakStackDepth;
	info.fCurrentStackDepth = TJSFrameArray_Length(&iself->fStack);
	info.fUsage = iself->fUsage;
	(*iself->fClass->fDebugProc)((TJSDebugInfo*)&info);
	if (!(iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING) &&
		info.fDebugFlag & SLIM_JSDEBUG_FLAG_BREAKING) {
		JSDebug_ThreadDumpCurrentSource(self, iself);
		JSDebug_ThreadDumpScope(self, iself);
		SLIM_DP(("******** JavaScript BreakPoint !!!!!!!! ********"));
		SLIM_JS_DP(iself->fClass, ("******** JavaScript BreakPoint !!!!!!!! ********"));
	}
	if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING &&
		!(info.fDebugFlag & SLIM_JSDEBUG_FLAG_BREAKING)) {
		SLIM_DP(("******** JavaScript Continue !!!!!!!! ********"));
		SLIM_JS_DP(iself->fClass, ("******** JavaScript Continue !!!!!!!! ********"));
	}
	iself->fBreakStackDepth = info.fBreakStackDepth;
	if (info.fDebugFlag & SLIM_JSDEBUG_FLAG_BREAKING)
		iself->fFrame.fFrameFlag |= SLIM_JSFRAME_FLAG_BREAKING;
	else
		iself->fFrame.fFrameFlag &= ~SLIM_JSFRAME_FLAG_BREAKING;
	if (iself->fFrame.fFrameFlag & SLIM_JSFRAME_FLAG_BREAKING) {
		TJSThread_WouldBlock(self); /* Wait until flag become none */
		return slim_false;
	}
	return slim_true;
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_ThreadNotifyObjectGet(TJSThread self, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v)
{
	TJSDebugInfo_ObjectGet info;
	TJSClass *classe;
	TJSFrame *frame;
	TJSString source;

	classe = TJSThread_JSClass(self);
	SLIM_ASSERT(TJSThread_IsProgress(self));
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_OBJECT_GET;
	info.fClass = classe;
	frame = TJSThread_LockFrame(self);
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
	if (frame->fTJSFunction)
		source = TJSFunction_SourceString(frame->fTJSFunction);
	else
#endif
		source = slim_nil;
	if (source) {
		info.fScriptSrc = TJSString_Lock(source);
		info.fOff = frame->fCurrentOfflen.off;
		info.fLen = frame->fCurrentOfflen.len;
	} else {
		info.fScriptSrc = SLIM_T("[native function]");
		info.fOff = 0;
		info.fLen = 0;
	}
	info.fObject = in_obj;
	info.fProp = in_prop;
	info.fValue = in_v;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
	if (source)
		TJSString_Unlock(source);
	TJSThread_UnlockFrame(self);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_SetDebugPrintProc(TJSClass *in_class, void (*in_printf_proc)(char *in_format, ...),
						  void (*in_debug_proc)(TJSDebugInfo *in_info))
{
	in_class->fPrintfProc = in_printf_proc;
	in_class->fDebugProc = in_debug_proc;
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_NotFunction(TJSThread self, TFixedString in_id, TJSValue *in_value)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.NotFunction.fMessageType = SLIM_JSERRMES_NOT_FUNCTION;
	info.u.NotFunction.fID = in_id;
	info.u.NotFunction.fValue = in_value;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_NotConstructor(TJSThread self, TFixedString in_id, TJSValue *in_value)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.NotConstructor.fMessageType = SLIM_JSERRMES_NOT_CONSTRUCTOR;
	info.u.NotConstructor.fID = in_id;
	info.u.NotConstructor.fValue = in_value;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_FailToObject(TJSThread self, TJSValue *in_value)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.FailToObject.fMessageType = SLIM_JSERRMES_FAIL_TOOBJECT;
	info.u.FailToObject.fValue = in_value;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_NullAccess(TJSThread self, TJSValue *in_left_value, TJSValue *in_right_value)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.NullAccess.fMessageType = SLIM_JSERRMES_NULL_ACCESS;
	info.u.NullAccess.fLeftValue = in_left_value;
	info.u.NullAccess.fRightValue = in_right_value;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_InNotObject(TJSThread self)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.InNotObject.fMessageType = SLIM_JSERRMES_IN_NOT_OBJECT;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_InstanceofNotFunction(TJSThread self)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.InstanceofNotFunction.fMessageType = SLIM_JSERRMES_INSTANCEOF_NOT_FUNCTION;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_NotGenericMethod(TJSThread self, TJSObject in_this)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.NotGenericMethod.fMessageType = SLIM_JSERRMES_NOT_GENERIC_METHOD;
	info.u.NotGenericMethod.fThis = in_this;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_OverArrayLength(TJSThread self)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.OverArrayLength.fMessageType = SLIM_JSERRMES_OVER_ARRAY_LENGTH;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_VariableNotDefined(TJSThread self, TFixedString in_id)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.VariableNotDefined.fMessageType = SLIM_JSERRMES_VARIABLE_NOT_DEFINED;
	info.u.VariableNotDefined.fID = in_id;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_NoMessage(TJSThread self, slim_int in_message_type)
{
	TJSClass *classe;
	TJSDebugInfo_NotifyError info;

	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = classe;
	info.fLine = TJSThread_CurrentLine(self);
	info.u.VariableNotDefined.fMessageType = in_message_type;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyErrorMessage_InvalidAssign(TJSClass *in_class, slim_int in_current_line)
{
	TJSDebugInfo_NotifyError info;

	if (!in_class->fDebugProc)
		return;
	info.fType = SLIM_JSDEBUG_NOTIFY_ERROR;
	info.fClass = in_class;
	info.fLine = in_current_line;
	info.u.InvalidAssign.fMessageType = SLIM_JSERRMES_INVALIDASSIGN;
	(*in_class->fDebugProc)((TJSDebugInfo*)&info);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyExecute(TJSThread self, iTJSThread *iself, TJSCode *in_code)
{
	slim_int len;
	TJSRegArray *reg;
	TJSValue v, v2;
	TJSObject obj;
	TJSDebugInfo_NotifyExecute info;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);

	if (!classe->fDebugProc)
		return;
	reg = TJSThread_LockReg(self);
	if (reg->fDVCookie != 0) {
		TJSThread_UnlockReg(self);
		return; /* second or more time because of wouldblock etc. */
	}

	slim_memset(&info, 0, sizeof(TJSDebugInfo_NotifyExecute));
	info.fType = SLIM_JSDEBUG_NOTIFY_EXECUTE;
	info.fClass = classe;
	info.fLine = in_code->uDebugInfo.fLine;
	info.fCodeType = in_code->uBase.fType;
	info.fObject = js_obj_nil;
	info.fStackDepth = TJSFrameArray_Length(&iself->fStack);
	info.fUsage = iself->fUsage;

	switch(info.fCodeType) {
	case JS_OPRTR_ASSIGN:
		/* Ugh!: conflict with JSDebug_ThreadNotifyAssign() */
		len = TJSRegArray_Length(reg);
		if (in_code->uFlag.fFlag & SLIM_JSCODE_FLAG_REFERENCE) {
			SLIM_VERIFY(TJSRegArray_GetItemRef(reg, len - 4, &obj, &info.fID));
		} else {
			obj = slim_nil;
			info.fID = slim_nil;
		}
		TJSRegArray_GetItemX(reg, len - 1, &v);
		info.fValue = &v;
		info.fObject = obj;
		(*classe->fDebugProc)((TJSDebugInfo*)&info);
		break;
	case JS_RSRV_RETURN:
		len = TJSRegArray_Length(reg);
		TJSRegArray_GetItem(reg, len - 1, &v);
		info.fValue = &v;
		(*classe->fDebugProc)((TJSDebugInfo*)&info);
		break;
	case JS_INST_JF:
	case JS_INST_JT:
		len = TJSRegArray_Length(reg);
		TJSRegArray_GetItemX(reg, len - 1, &v);
		info.fBool = TJSValue_ToBoolean(&v);
		info.fCodeFlag = in_code->uDebugInfo.fFlag;
		if (info.fCodeFlag & (SLIM_JSCODE_DEBUG_FLAG_IF|SLIM_JSCODE_DEBUG_FLAG_WHILE|
			SLIM_JSCODE_DEBUG_FLAG_DO)) {
			(*classe->fDebugProc)((TJSDebugInfo*)&info);
		}
		break;
	case JS_INST_J:
		info.fCodeFlag = in_code->uDebugInfo.fFlag;
		if (info.fCodeFlag & (SLIM_JSCODE_DEBUG_FLAG_CONTINUE|SLIM_JSCODE_DEBUG_FLAG_BREAK|
			SLIM_JSCODE_DEBUG_FLAG_DEFAULT)) {
			(*classe->fDebugProc)((TJSDebugInfo*)&info);
		}
		break;
	case JS_RSRV_WITH:
	case JS_INST_POPWITH:
		(*classe->fDebugProc)((TJSDebugInfo*)&info);
		break;
	case JS_RSRV_CASE:
		len = TJSRegArray_Length(reg);
		TJSRegArray_GetItemX(reg, len - 2, &v);
		TJSRegArray_GetItemX(reg, len - 1, &v2);
		info.fBool = TJSValue_strictEqual(&v, &v2, slim_nil);
		(*classe->fDebugProc)((TJSDebugInfo*)&info);
		break;
	case JS_RSRV_FOR:
		(*classe->fDebugProc)((TJSDebugInfo*)&info);
		break;
	case JS_RSRV_VAR:
		info.fID = in_code->uID.fID;
		(*classe->fDebugProc)((TJSDebugInfo*)&info);
		break;
	}
	TJSThread_UnlockReg(self);
}
#endif

#ifdef SLIM_CONFIG_JS_DEBUG
void
JSDebug_NotifyAssign(TJSThread self, iTJSThread *iself, TJSCode *in_code, TJSObject in_obj, TFixedString in_id,
				   TJSValue *in_value)
{
	/* compound assign or unary assign */
	TJSDebugInfo_NotifyExecute info;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(self);
	if (!classe->fDebugProc)
		return;
	slim_memset(&info, 0, sizeof(TJSDebugInfo_NotifyExecute));
	info.fType = SLIM_JSDEBUG_NOTIFY_EXECUTE;
	info.fClass = classe;
	info.fLine = in_code->uDebugInfo.fLine;
	info.fCodeType = in_code->uBase.fType;
	info.fStackDepth = TJSFrameArray_Length(&iself->fStack);
	info.fUsage = iself->fUsage;
	info.fObject = in_obj;
	info.fID = in_id;
	v = *in_value;
	info.fValue = &v;
	(*classe->fDebugProc)((TJSDebugInfo*)&info);
}
#endif
#endif /* end !SLIM_CONFIG_LOOM */
